# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""What the style's keys, its item view cache, dialog bands and the portal change."""

from __future__ import annotations

import os
import sys
import time
import unittest
from collections.abc import Callable
from pathlib import Path

from PyQt6.QtCore import QMetaObject, QRect, QSize, QStringListModel, Qt, QVariant
from PyQt6.QtDBus import QDBusConnection, QDBusMessage, QDBusVariant
from PyQt6.QtGui import QColor, QImage, QPainter, QPalette
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import (
    QApplication,
    QDialog,
    QLabel,
    QListView,
    QStyle,
    QStyleOptionSlider,
    QStyleOptionViewItem,
    QToolBar,
    QVBoxLayout,
)
from style_under_test import big_application

CONFIG_HOME = Path(os.environ["XDG_CONFIG_HOME"])
STYLE_CONFIG = CONFIG_HOME / "big-qt-themerc"
PRIVATE_BUS_MARKER = "BIG_QT_THEME_STYLE_KEYS_BUS"
PORTAL_SERVICE = "org.freedesktop.portal.Desktop"
CONTRAST_SCHEME = "StyleKeysContrast"
CONTRAST_WINDOW = QColor(4, 5, 6)

# Adwaita's row heights (breezemetrics.h): a plain row, and a sidebar's.
ITEM_VIEW_HEIGHT = 34
SIDEBAR_ITEM_HEIGHT = 38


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
        "[Colors:Window]\nBackgroundNormal=4,5,6\n", encoding="utf-8"
    )
    settings = STYLE_CONFIG.read_text(encoding="utf-8").replace(
        "[Style]\n", f"[Style]\nHighContrastColorScheme={CONTRAST_SCHEME}\n", 1
    )
    STYLE_CONFIG.write_text(settings, encoding="utf-8")
    return settings


def reload_style_settings(
    application: QApplication, stock: str, settings: str = ""
) -> None:
    """Load the stock settings with these [Style] keys added."""
    STYLE_CONFIG.write_text(
        stock.replace("[Style]\n", f"[Style]\n{settings}", 1), encoding="utf-8"
    )
    QMetaObject.invokeMethod(application.style(), "configurationChanged")
    application.processEvents()


def wait_until(condition: Callable[[], bool], step: Callable[[], None]) -> bool:
    deadline = time.monotonic() + 5
    while not condition():
        if time.monotonic() > deadline:
            return False
        step()
        QTest.qWait(50)
    return True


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


def send_contrast(connection: QDBusConnection, contrast: int) -> None:
    signal = QDBusMessage.createSignal(
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.Settings",
        "SettingChanged",
    )
    signal.setArguments(
        ["org.freedesktop.appearance", "contrast", QDBusVariant(QVariant(contrast))]
    )
    connection.send(signal)


def bus_round_trip(connection: QDBusConnection) -> None:
    """Return once the bus has handled what the connection sent before."""
    connection.interface().isServiceRegistered(PORTAL_SERVICE)


class StyleKeysTest(unittest.TestCase):
    """Settings keys reach what they name, and only the portal sets contrast."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.stock_settings = prepare_settings()
        cls.application = big_application()

    def test_scroll_bar_handle_reads_keys(self) -> None:
        style = self.application.style()
        self.addCleanup(reload_style_settings, self.application, self.stock_settings)
        # Defaults keep an 8 px handle, 3 px at rest and a 19 px extent;
        # otherwise the thickness, its percentage at rest, and the thickness
        # plus padding on each side and the separator's pixel.
        cases = {
            "": (19, 8, 3),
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

    def test_contrast_follows_portal_sender_only(self) -> None:
        portal = QDBusConnection.connectToBus(
            QDBusConnection.BusType.SessionBus, "style-keys-portal"
        )
        intruder = QDBusConnection.connectToBus(
            QDBusConnection.BusType.SessionBus, "style-keys-intruder"
        )
        self.addCleanup(QDBusConnection.disconnectFromBus, "style-keys-portal")
        self.addCleanup(QDBusConnection.disconnectFromBus, "style-keys-intruder")
        self.assertTrue(portal.registerService(PORTAL_SERVICE))

        def high_contrast() -> bool:
            return window_color(self.application).name() == CONTRAST_WINDOW.name()

        def stock_contrast() -> bool:
            return not high_contrast()

        self.addCleanup(wait_until, stock_contrast, lambda: send_contrast(portal, 0))
        # Repeated until the style has learned who owns the portal's name.
        self.assertTrue(wait_until(high_contrast, lambda: send_contrast(portal, 1)))

        send_contrast(intruder, 0)
        bus_round_trip(intruder)
        bus_round_trip(QDBusConnection.sessionBus())
        QTest.qWait(200)
        self.assertTrue(high_contrast())

        self.assertTrue(wait_until(stock_contrast, lambda: send_contrast(portal, 0)))


def main() -> None:
    # The portal and another sender need a bus of their own, which nothing
    # else is on and which activates nothing.
    if os.environ.get(PRIVATE_BUS_MARKER) != "1":
        sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
        from run_style_contract_test import PRIVATE_BUS_CONFIG

        config = CONFIG_HOME / "session-bus.conf"
        config.write_text(
            PRIVATE_BUS_CONFIG.format(directory=CONFIG_HOME), encoding="utf-8"
        )
        os.environ[PRIVATE_BUS_MARKER] = "1"
        os.execvp(
            "dbus-run-session",
            [
                "dbus-run-session",
                f"--config-file={config}",
                "--",
                sys.executable,
                *sys.argv,
            ],
        )
    unittest.main()


if __name__ == "__main__":
    main()
