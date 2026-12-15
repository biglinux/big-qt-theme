# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""What the style's keys, its item view cache, dialog bands and the portal change."""

from __future__ import annotations

import os
import re
import unittest
from pathlib import Path

from private_portal import (
    bus_round_trip,
    main_on_private_bus,
    portal_connection,
    send_appearance,
    wait_until,
)
from PyQt6.QtCore import QMetaObject, QRect, QSize, QStringListModel, Qt
from PyQt6.QtDBus import QDBusConnection, QDBusMessage
from PyQt6.QtGui import QColor, QImage, QPainter, QPalette
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import (
    QAbstractScrollArea,
    QApplication,
    QDialog,
    QDialogButtonBox,
    QDockWidget,
    QFrame,
    QGraphicsScene,
    QGraphicsView,
    QHBoxLayout,
    QLabel,
    QListView,
    QListWidget,
    QMainWindow,
    QMenu,
    QStyle,
    QStyledItemDelegate,
    QStyleOptionFrame,
    QStyleOptionSlider,
    QStyleOptionViewItem,
    QToolBar,
    QVBoxLayout,
    QWidget,
)
from style_under_test import big_application, reload_style_settings

CONFIG_HOME = Path(os.environ["XDG_CONFIG_HOME"])
STYLE_CONFIG = CONFIG_HOME / "big-qt-themerc"
CONTRAST_SCHEME = "StyleKeysContrast"
CONTRAST_WINDOW = QColor(4, 5, 6)

# Row heights (breezemetrics.h): a plain row, and a sidebar's.
ITEM_VIEW_HEIGHT = 30
SIDEBAR_ITEM_HEIGHT = 32


def prepare_settings() -> str:
    """Give the tools area a header color and high contrast a scheme of its own."""
    kdeglobals = CONFIG_HOME / "kdeglobals"
    kdeglobals.write_text(
        kdeglobals.read_text(encoding="utf-8")
        + "[Colors:Header]\nBackgroundNormal=200,210,230\n",
        encoding="utf-8",
    )
    schemes = Path(os.environ["XDG_DATA_HOME"]) / "color-schemes"
    schemes.mkdir(parents=True, exist_ok=True)
    (schemes / f"{CONTRAST_SCHEME}.colors").write_text(
        "[Colors:Window]\nBackgroundNormal=4,5,6\n"
        "[Colors:Header]\nBackgroundNormal=8,9,10\n",
        encoding="utf-8",
    )
    settings = STYLE_CONFIG.read_text(encoding="utf-8").replace(
        "[Style]\n", f"[Style]\nHighContrastColorScheme={CONTRAST_SCHEME}\n", 1
    )
    STYLE_CONFIG.write_text(settings, encoding="utf-8")
    return settings


def scroll_bar_handle_width(style: QStyle, *, hovered: bool) -> int:
    extent = style.pixelMetric(QStyle.PixelMetric.PM_ScrollBarExtent)
    option = QStyleOptionSlider()
    option.rect = QRect(0, 0, extent, 100)
    option.orientation = Qt.Orientation.Vertical
    option.state = QStyle.StateFlag.State_Enabled
    if hovered:
        option.state |= QStyle.StateFlag.State_MouseOver
    image = QImage(option.rect.size(), QImage.Format.Format_ARGB32_Premultiplied)
    image.fill(QColor(0, 0, 0, 0))
    painter = QPainter(image)
    style.drawControl(QStyle.ControlElement.CE_ScrollBarSlider, option, painter, None)
    painter.end()
    return sum(1 for x in range(extent) if image.pixelColor(x, 50).alpha() > 0)


def entry_corner_inset(style: QStyle) -> int:
    """Return how many pixels of an entry's top row its rounded corner leaves clear."""
    option = QStyleOptionFrame()
    option.rect = QRect(0, 0, 120, 40)
    option.lineWidth = 1
    option.state = QStyle.StateFlag.State_Enabled
    image = QImage(option.rect.size(), QImage.Format.Format_ARGB32_Premultiplied)
    image.fill(QColor(0, 0, 0, 0))
    painter = QPainter(image)
    style.drawPrimitive(QStyle.PrimitiveElement.PE_PanelLineEdit, option, painter, None)
    painter.end()
    return next(x for x in range(image.width()) if image.pixelColor(x, 0).alpha() > 127)


def entry_edge_pixel(style: QStyle, application: QApplication) -> QColor:
    """Return the middle pixel of an entry's left edge, over the window colour."""
    option = QStyleOptionFrame()
    option.rect = QRect(0, 0, 120, 32)
    option.lineWidth = 1
    option.state = QStyle.StateFlag.State_Enabled
    option.palette = application.palette()
    image = QImage(option.rect.size(), QImage.Format.Format_ARGB32_Premultiplied)
    image.fill(window_color(application))
    painter = QPainter(image)
    style.drawPrimitive(QStyle.PrimitiveElement.PE_FrameLineEdit, option, painter, None)
    painter.end()
    return image.pixelColor(0, 16)


def item_height(view: QListView) -> int:
    option = QStyleOptionViewItem()
    option.initFrom(view)
    option.rect = QRect(0, 0, view.viewport().width(), 20)
    size = view.style().sizeFromContents(
        QStyle.ContentsType.CT_ItemViewItem, option, QSize(10, 10), view
    )
    return size.height()


def shown_list_view(test: unittest.TestCase, model: QStringListModel) -> QListView:
    view = QListView()
    view.setModel(model)
    view.resize(200, 200)
    view.show()
    test.assertTrue(QTest.qWaitForWindowExposed(view))
    test.addCleanup(view.close)
    return view


def window_color(application: QApplication) -> QColor:
    return application.palette().color(
        QPalette.ColorGroup.Active, QPalette.ColorRole.Window
    )


class KFilePlacesView(QListWidget):
    """The KDE Places sidebar class of Dolphin and the file dialogs."""


class StyleKeysTest(unittest.TestCase):
    """Settings keys reach what they name, and only the portal sets contrast."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.stock_settings = prepare_settings()
        cls.application = big_application()

    def test_scroll_bar_handle_reads_keys(self) -> None:
        style = self.application.style()
        self.addCleanup(reload_style_settings, self.application, self.stock_settings)
        # Defaults keep an 8 px handle, 3 px at rest and a 15 px extent;
        # otherwise the thickness, its percentage at rest, and the thickness
        # plus padding on each side and the separator's pixel.
        cases = {
            "": (15, 8, 3),
            (
                "ScrollBarSliderThicknessMouseOver=12\n"
                "ScrollBarSliderThicknessMouseNotOverPercent=50\n"
                "ScrollBarSliderPadding=2\n"
            ): (17, 12, 6),
        }
        for settings, expected in cases.items():
            with self.subTest(settings=settings):
                reload_style_settings(self.application, self.stock_settings, settings)
                measured = (
                    style.pixelMetric(QStyle.PixelMetric.PM_ScrollBarExtent),
                    scroll_bar_handle_width(style, hovered=True),
                    scroll_bar_handle_width(style, hovered=False),
                )
                self.assertEqual(measured, expected)

    def test_frame_radius_follows_window_radius(self) -> None:
        style = self.application.style()
        self.addCleanup(reload_style_settings, self.application, self.stock_settings)
        # Unset, the frame radius is the window's at libadwaita's 9 to 15:
        # what a custom radius of three fifths of the window's draws.
        for window_radius in (10, 20):
            with self.subTest(window_radius=window_radius):
                STYLE_CONFIG.write_text(
                    f"{self.stock_settings}[Windeco]\nWindowCornerRadius={window_radius}\n",
                    encoding="utf-8",
                )
                QMetaObject.invokeMethod(style, "configurationChanged")
                self.application.processEvents()
                derived = entry_corner_inset(style)
                reload_style_settings(
                    self.application,
                    self.stock_settings,
                    f"FrameCornerRadius=FCR_Custom\nFrameCustomCornerRadius={window_radius * 3 / 5}\n",
                )
                self.assertEqual(derived, entry_corner_inset(style))

    def test_entry_edge_reads_key(self) -> None:
        style = self.application.style()
        self.addCleanup(reload_style_settings, self.application, self.stock_settings)
        text = self.application.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Text)
        # Unset, the entry is its fill alone, as libadwaita draws it; BigStyle's
        # weight draws its edge toward the text colour.
        bare = entry_edge_pixel(style, self.application)
        reload_style_settings(self.application, self.stock_settings, "EntryEdgeAlpha=60\n")
        edged = entry_edge_pixel(style, self.application)
        window = window_color(self.application)
        expected = [round(w * 0.4 + t * 0.6) for w, t in zip(window.getRgb()[:3], text.getRgb()[:3])]
        for channel, value in zip(edged.getRgb()[:3], expected):
            self.assertAlmostEqual(channel, value, delta=1)
        self.assertNotEqual(bare.rgb(), edged.rgb())

    def test_destructive_answer_takes_bigstyle_tint(self) -> None:
        self.addCleanup(reload_style_settings, self.application, self.stock_settings)
        # BigStyle's GTK destructive-action: its hue at 15 % over the plane.
        reload_style_settings(
            self.application,
            self.stock_settings,
            "DestructiveTint=194,39,45\nDestructiveTintText=231,150,151\n",
        )
        box = QDialogButtonBox(QDialogButtonBox.StandardButton.Discard)
        box.resize(320, 50)
        box.show()
        self.assertTrue(QTest.qWaitForWindowExposed(box))
        self.addCleanup(box.close)
        discard = box.button(QDialogButtonBox.StandardButton.Discard)
        face = box.grab().toImage().pixelColor(discard.geometry().left() + 6, discard.geometry().center().y())
        plane = window_color(self.application)
        expected = [round(p * 0.85 + t * 0.15) for p, t in zip(plane.getRgb()[:3], (194, 39, 45))]
        for channel, value in zip(face.getRgb()[:3], expected):
            self.assertAlmostEqual(channel, value, delta=2)

    def test_shortcut_underline_follows_mnemonics(self) -> None:
        style = self.application.style()
        self.addCleanup(reload_style_settings, self.application, self.stock_settings)
        label = QLabel("&File")
        label.show()
        self.assertTrue(QTest.qWaitForWindowExposed(label))
        self.addCleanup(label.close)

        def underlined() -> bool:
            return bool(style.styleHint(QStyle.StyleHint.SH_UnderlineShortcut))

        # Auto shows them only while Alt is held.
        cases = {
            "MN_NEVER": (False, False),
            "MN_AUTO": (False, True),
            "MN_ALWAYS": (True, True),
        }
        for mode, expected in cases.items():
            with self.subTest(mode=mode):
                reload_style_settings(
                    self.application, self.stock_settings, f"MnemonicsMode={mode}\n"
                )
                at_rest = underlined()
                QTest.keyPress(label, Qt.Key.Key_Alt)
                with_alt = underlined()
                QTest.keyRelease(label, Qt.Key.Key_Alt)
                self.assertEqual((at_rest, with_alt), expected)

    def test_item_view_property_connects_once(self) -> None:
        model = QStringListModel(["Display"])
        view = shown_list_view(self, model)
        item_height(view)
        connections = view.receivers(view.destroyed)

        for value in range(20):
            view.setProperty("_styleKeysProbe", value)
            item_height(view)

        self.assertEqual(view.receivers(view.destroyed), connections)
        view.setProperty("_kde_side_panel_view", True)
        self.assertEqual(item_height(view), SIDEBAR_ITEM_HEIGHT)

    def test_list_view_mode_change_reaches_rows(self) -> None:
        model = QStringListModel(["Display"])
        view = shown_list_view(self, model)

        heights = [item_height(view)]
        view.setViewMode(QListView.ViewMode.IconMode)
        heights.append(item_height(view))
        view.setViewMode(QListView.ViewMode.ListMode)
        heights.append(item_height(view))

        self.assertEqual(
            heights, [ITEM_VIEW_HEIGHT, SIDEBAR_ITEM_HEIGHT, ITEM_VIEW_HEIGHT]
        )

    def test_icon_sidebar_selection_has_square_corners(self) -> None:
        """Guards: render: a row with no margin leaves no wedge of the pane at its corners."""

        class FullWidthDelegate(QStyledItemDelegate):
            def sizeHint(self, option, index) -> QSize:
                return QSize(self.parent().viewport().width(), 80)

        view = QListView()
        view.setViewMode(QListView.ViewMode.IconMode)
        view.setMovement(QListView.Movement.Static)
        view.setWrapping(False)
        view.setSpacing(0)
        view.setItemDelegate(FullWidthDelegate(view))
        model = QStringListModel(["Interface", "Display"])
        view.setModel(model)
        view.setCurrentIndex(model.index(0))
        view.resize(130, 300)
        view.show()
        self.assertTrue(QTest.qWaitForWindowExposed(view))
        self.addCleanup(view.close)

        image = view.grab().toImage()
        row = view.visualRect(model.index(0))
        # The row paints from one pixel below its top, the sidebar's inset.
        top_corner = image.pixelColor(row.left(), row.top() + 1)
        bottom_corner = image.pixelColor(row.right(), row.bottom() - 1)
        side = image.pixelColor(row.left(), row.center().y())
        unselected = view.visualRect(model.index(1))
        pane = image.pixelColor(unselected.left(), unselected.center().y())
        self.assertNotEqual(side.name(), pane.name())
        self.assertEqual(top_corner.name(), side.name())
        self.assertEqual(bottom_corner.name(), side.name())

    def test_dialog_band_skips_hidden_toolbar(self) -> None:
        def top_and_window(toolbar_shown: bool) -> tuple[QColor, QColor]:
            dialog = QDialog()
            layout = QVBoxLayout(dialog)
            toolbar = QToolBar()
            toolbar.addAction("Open")
            layout.addWidget(toolbar)
            layout.addWidget(QLabel("Body"))
            toolbar.setVisible(toolbar_shown)
            dialog.resize(240, 160)
            dialog.show()
            self.assertTrue(QTest.qWaitForWindowExposed(dialog))
            image = dialog.grab().toImage()
            dialog.close()
            return (
                image.pixelColor(image.width() // 2, 1),
                dialog.palette().color(QPalette.ColorRole.Window),
            )

        top, window = top_and_window(True)
        self.assertNotEqual(top.name(), window.name())
        top, window = top_and_window(False)
        self.assertEqual(top.name(), window.name())

    def high_contrast(self) -> bool:
        return window_color(self.application).name() == CONTRAST_WINDOW.name()

    def stock_contrast(self) -> bool:
        return not self.high_contrast()

    def turn_high_contrast_on(self, portal: QDBusConnection) -> None:
        self.addCleanup(
            wait_until,
            self.stock_contrast,
            lambda: send_appearance(portal, "contrast", 0),
        )
        # Repeated until the style has learned who owns the portal's name.
        self.assertTrue(
            wait_until(
                self.high_contrast, lambda: send_appearance(portal, "contrast", 1)
            )
        )

    def test_portal_signals_match_their_namespaces(self) -> None:
        bus = QDBusConnection.sessionBus()
        reply = bus.call(
            QDBusMessage.createMethodCall(
                "org.freedesktop.DBus",
                "/org/freedesktop/DBus",
                "org.freedesktop.DBus.Debug.Stats",
                "GetAllMatchRules",
            )
        )
        # The statistics interface is optional in a bus daemon; any other
        # error is the test's to report.
        if reply.errorName() in (
            "org.freedesktop.DBus.Error.UnknownInterface",
            "org.freedesktop.DBus.Error.UnknownMethod",
        ):
            self.skipTest(f"no match rule statistics: {reply.errorMessage()}")
        self.assertEqual(
            reply.type(), QDBusMessage.MessageType.ReplyMessage, reply.errorMessage()
        )
        rules = reply.arguments()[0][bus.baseService()]

        namespaces = [
            re.search(r"arg0='([^']*)'", rule)
            for rule in rules
            if "member='SettingChanged'" in rule
        ]
        self.assertEqual(
            sorted(match[1] if match else "" for match in namespaces),
            ["org.freedesktop.appearance", "org.gnome.desktop.interface"],
        )

    def test_contrast_follows_portal_sender_only(self) -> None:
        portal = portal_connection(self, "style-keys-portal")
        intruder = QDBusConnection.connectToBus(
            QDBusConnection.BusType.SessionBus, "style-keys-intruder"
        )
        self.addCleanup(QDBusConnection.disconnectFromBus, "style-keys-intruder")
        self.turn_high_contrast_on(portal)

        send_appearance(intruder, "contrast", 0)
        bus_round_trip(intruder)
        bus_round_trip(QDBusConnection.sessionBus())
        QTest.qWait(200)
        self.assertTrue(self.high_contrast())

        self.assertTrue(
            wait_until(
                self.stock_contrast, lambda: send_appearance(portal, "contrast", 0)
            )
        )

    def test_sidebar_takes_the_tools_area_tone_without_a_set_color(self) -> None:
        # The sidebar and the toolbars above it frame the view in one tone, as
        # libadwaita's sidebar and header bar do. Dolphin's places view is
        # styled apart, its Window shifted for its section titles.
        class KFilePlacesView(QListView):
            pass

        unset = self.stock_settings.replace("SidebarBackground=200,210,230\n", "")
        self.addCleanup(reload_style_settings, self.application, self.stock_settings)
        reload_style_settings(self.application, unset)
        # prepare_settings() gives the scheme's header this color.
        header = QColor(200, 210, 230)
        for kind in (QListWidget, KFilePlacesView):
            with self.subTest(view=kind.__name__):
                sidebar = kind()
                sidebar.setProperty("_kde_side_panel_view", True)
                palette = sidebar.palette()
                palette.setColor(QPalette.ColorRole.Base, QColor(0, 0, 0, 0))
                sidebar.setPalette(palette)
                sidebar.resize(160, 120)
                sidebar.show()
                sidebar.activateWindow()
                self.assertTrue(QTest.qWaitForWindowActive(sidebar))
                fill = sidebar.grab().toImage().pixelColor(80, 100)
                sidebar.close()
                self.assertEqual(fill.rgb(), header.rgb(), fill.name())

    def test_sidebar_keeps_a_gutter_around_its_rows(self) -> None:
        # libadwaita's sidebar rows sit 6 px in from the pane's edges.
        sidebar = QListWidget()
        sidebar.setProperty("_kde_side_panel_view", True)
        sidebar.addItem("Home")
        sidebar.resize(160, 120)
        sidebar.show()
        self.assertTrue(QTest.qWaitForWindowExposed(sidebar))
        viewport = sidebar.viewport().geometry()
        sidebar.close()
        self.assertEqual(viewport.left(), 6)
        self.assertEqual(sidebar.width() - 1 - viewport.right(), 6)

    def test_dolphin_labels_selection_in_its_text_color(self) -> None:
        # Dolphin labels a selected item in the selection text color; on the
        # light tint the style selects with, white would not read. It reads
        # the palette from its viewport, a QGraphicsView, then from its scene.
        class KItemListContainer(QAbstractScrollArea):
            pass

        container = KItemListContainer()
        scene = QGraphicsScene(container)
        container.setViewport(QGraphicsView(scene))
        container.setFrameShape(QFrame.Shape.NoFrame)
        container.ensurePolished()
        role = QPalette.ColorRole

        def labels() -> tuple[str, str]:
            return (
                container.viewport().palette().color(role.HighlightedText).name(),
                scene.palette().color(role.HighlightedText).name(),
            )

        text = container.viewport().palette().color(role.Text).name()
        self.assertEqual(labels(), (text, text))

        stock = QPalette(self.application.palette())
        self.addCleanup(self.application.setPalette, stock)
        changed = QPalette(stock)
        changed.setColor(role.Text, QColor("#123456"))
        self.application.setPalette(changed)
        QTest.qWait(10)
        self.assertEqual(labels(), ("#123456", "#123456"))

    def test_high_contrast_surfaces_opaque(self) -> None:
        # Every opacity key, and the sidebar's alpha, at 60 %: alpha 153.
        translucent = self.stock_settings.replace("=100\n", "=60\n").replace(
            "SidebarBackground=200,210,230\n", "SidebarBackground=200,210,230,153\n"
        )
        self.addCleanup(reload_style_settings, self.application, self.stock_settings)
        reload_style_settings(self.application, translucent, "MenuOpacity=60\n")
        portal = portal_connection(self, "style-keys-opacity-portal")

        def shown_main_window() -> QMainWindow:
            window = QMainWindow()
            window.menuBar().addMenu("File")
            window.addToolBar("Tools").addAction("New")
            window.resize(200, 120)
            window.ensurePolished()
            window.show()
            self.assertTrue(QTest.qWaitForWindowExposed(window))
            return window

        open_window = shown_main_window()
        self.addCleanup(open_window.close)
        # A sidebar on the left half, the window's plane on the right.
        central = QWidget()
        layout = QHBoxLayout(central)
        layout.setContentsMargins(0, 0, 0, 0)
        sidebar = QListWidget()
        sidebar.setProperty("_kde_side_panel_view", True)
        palette = sidebar.viewport().palette()
        palette.setColor(sidebar.viewport().backgroundRole(), QColor(0, 0, 0, 0))
        sidebar.viewport().setPalette(palette)
        layout.addWidget(sidebar, 1)
        layout.addWidget(QWidget(), 1)
        open_window.setCentralWidget(central)
        open_window.resize(400, 160)
        QTest.qWait(50)

        def surfaces() -> dict[str, int]:
            window = shown_main_window()
            image = window.grab().toImage()
            window.close()
            dialog = QDialog()
            dialog.resize(200, 120)
            dialog.ensurePolished()
            menu = QMenu()
            menu.addAction("Open")
            menu.ensurePolished()
            menu_image = menu.grab().toImage()
            open_image = open_window.grab().toImage()
            translucent_window = window.testAttribute(
                Qt.WidgetAttribute.WA_TranslucentBackground
            )
            return {
                "window": image.pixelColor(100, 100).alpha(),
                "window alpha channel": 255 if translucent_window else 0,
                "tools area": image.pixelColor(100, 5).alpha(),
                "dialog": dialog.grab().toImage().pixelColor(100, 60).alpha(),
                "menu": menu_image.pixelColor(
                    menu_image.width() // 2, menu_image.height() // 2
                ).alpha(),
                "open window": open_image.pixelColor(300, 140).alpha(),
                "open tools area": open_image.pixelColor(300, 5).alpha(),
                "open sidebar": open_image.pixelColor(100, 140).alpha(),
            }

        translucent_surfaces = dict.fromkeys(
            (
                "window",
                "tools area",
                "dialog",
                "menu",
                "open window",
                "open tools area",
                "open sidebar",
            ),
            153,
        )
        self.assertEqual(
            surfaces(), {**translucent_surfaces, "window alpha channel": 255}
        )
        self.turn_high_contrast_on(portal)
        self.assertEqual(
            surfaces(),
            {**dict.fromkeys(translucent_surfaces, 255), "window alpha channel": 0},
        )
        self.assertTrue(
            wait_until(
                self.stock_contrast, lambda: send_appearance(portal, "contrast", 0)
            )
        )
        self.assertEqual(
            surfaces(), {**translucent_surfaces, "window alpha channel": 255}
        )

    def test_high_contrast_floating_sidebar_opaque(self) -> None:
        translucent = (
            self.stock_settings.replace("=100\n", "=60\n")
            .replace(
                "SidebarBackground=200,210,230\n",
                "SidebarBackground=200,210,230,153\n",
            )
            .replace("Layout=integrated\n", "Layout=floating\n")
        )
        self.addCleanup(reload_style_settings, self.application, self.stock_settings)
        reload_style_settings(self.application, translucent)
        portal = portal_connection(self, "style-keys-card-portal")

        window = QMainWindow()
        sidebar = KFilePlacesView()
        palette = sidebar.viewport().palette()
        palette.setColor(sidebar.viewport().backgroundRole(), QColor(0, 0, 0, 0))
        sidebar.viewport().setPalette(palette)
        dock = QDockWidget()
        dock.setTitleBarWidget(QWidget())
        dock.setWidget(sidebar)
        window.addDockWidget(Qt.DockWidgetArea.LeftDockWidgetArea, dock)
        window.setCentralWidget(QWidget())
        window.resize(400, 300)
        window.ensurePolished()
        window.show()
        self.addCleanup(window.close)
        self.assertTrue(QTest.qWaitForWindowExposed(window))

        def card_alpha() -> int:
            middle = dock.geometry().center()
            return window.grab().toImage().pixelColor(middle).alpha()

        self.assertEqual(card_alpha(), 153)
        self.turn_high_contrast_on(portal)
        self.assertEqual(card_alpha(), 255)


if __name__ == "__main__":
    main_on_private_bus()
