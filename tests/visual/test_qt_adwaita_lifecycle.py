# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Verify what polish, unpolish and a settings reload leave behind."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

from private_portal import (
    main_on_private_bus,
    portal_connection,
    send_appearance,
    wait_until,
)
from PyQt6.QtCore import (
    QEvent,
    QMargins,
    QMetaObject,
    QPointF,
    QRect,
    Qt,
)
from PyQt6.QtDBus import QDBusConnection
from PyQt6.QtGui import (
    QAction,
    QColor,
    QFocusEvent,
    QHoverEvent,
    QImage,
    QPainter,
    QPalette,
)
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import (
    QApplication,
    QCalendarWidget,
    QCheckBox,
    QComboBox,
    QDialog,
    QDialogButtonBox,
    QDockWidget,
    QGraphicsOpacityEffect,
    QLineEdit,
    QMainWindow,
    QMenu,
    QPushButton,
    QSpinBox,
    QSplitter,
    QStyle,
    QStyleFactory,
    QStyleOptionToolButton,
    QToolButton,
    QWidget,
)

STYLE_CONFIG = Path(os.environ["XDG_CONFIG_HOME"]) / "big-qt-themerc"
STOCK_STYLE_CONFIG = STYLE_CONFIG.read_text(encoding="utf-8")


def reload_style_settings(application: QApplication, settings: str = "") -> None:
    """Load the runner's settings with these [Style] keys added."""
    STYLE_CONFIG.write_text(
        STOCK_STYLE_CONFIG.replace("[Style]\n", f"[Style]\n{settings}", 1),
        encoding="utf-8",
    )
    QMetaObject.invokeMethod(application.style(), "configurationChanged")
    application.processEvents()


def set_portal_contrast(
    test: unittest.TestCase,
    application: QApplication,
    portal: QDBusConnection,
    *,
    high: bool,
) -> None:
    """Announce the contrast as the portal until the style has taken it."""
    caret = QStyle.PixelMetric.PM_TextCursorWidth
    stock_caret = QStyleFactory.create("Fusion").pixelMetric(caret)

    def taken() -> bool:
        return (application.style().pixelMetric(caret) != stock_caret) == high

    # Repeated until the style has learned who owns the portal's name.
    test.assertTrue(
        wait_until(taken, lambda: send_appearance(portal, "contrast", int(high)))
    )
    application.processEvents()


def splitter_proxies(window: QWidget) -> list[QWidget]:
    return [
        child
        for child in window.findChildren(QWidget)
        if child.metaObject().className() == "Big::SplitterProxy"
    ]


def palette_color(palette: QPalette, role: QPalette.ColorRole) -> QColor:
    return palette.color(QPalette.ColorGroup.Active, role)


def menu_arrow_image(button: QToolButton, *, hovered: bool) -> QImage:
    """Draw the menu arrow of a flat split tool button, the arrow hovered or not."""
    option = QStyleOptionToolButton()
    option.initFrom(button)
    option.rect = QRect(0, 0, 16, 16)
    option.features = (
        QStyleOptionToolButton.ToolButtonFeature.HasMenu
        | QStyleOptionToolButton.ToolButtonFeature.MenuButtonPopup
    )
    option.state = QStyle.StateFlag.State_Enabled | QStyle.StateFlag.State_AutoRaise
    if hovered:
        option.state |= QStyle.StateFlag.State_MouseOver
        option.activeSubControls = QStyle.SubControl.SC_ToolButtonMenu
    image = QImage(16, 16, QImage.Format.Format_ARGB32_Premultiplied)
    image.fill(QColor("#ffffff"))
    painter = QPainter(image)
    button.style().drawPrimitive(
        QStyle.PrimitiveElement.PE_IndicatorArrowDown, option, painter, button
    )
    painter.end()
    return image


class KMultiTabBar(QWidget):
    """Stand in for KDE's side bar of tabs, which the style knows by class name."""


class AdwaitaLifecycleTest(unittest.TestCase):
    """Exercise every Adwaita widget mutation through unpolish()."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = QApplication.instance() or QApplication([])
        if cls.application.style().objectName().lower() != "big":
            raise AssertionError("test requires the style plugin under validation")

    def test_line_edit_palette_is_restored(self) -> None:
        editor = QLineEdit()
        original = QPalette(editor.palette())
        original.setColor(QPalette.ColorRole.Base, QColor("#123456"))
        original.setColor(QPalette.ColorRole.PlaceholderText, QColor("#abcdef"))
        editor.setPalette(original)
        editor.ensurePolished()

        self.assertNotEqual(
            palette_color(editor.palette(), QPalette.ColorRole.Base), QColor("#123456")
        )
        editor.style().unpolish(editor)
        self.assertEqual(
            palette_color(editor.palette(), QPalette.ColorRole.Base), QColor("#123456")
        )
        self.assertEqual(
            palette_color(editor.palette(), QPalette.ColorRole.PlaceholderText),
            QColor("#abcdef"),
        )

    def test_spin_box_editor_palette_is_restored(self) -> None:
        spin_box = QSpinBox()
        editor = spin_box.findChild(
            QLineEdit, options=Qt.FindChildOption.FindDirectChildrenOnly
        )
        self.assertIsNotNone(editor)
        original = QPalette(editor.palette())
        original.setColor(QPalette.ColorRole.Base, QColor("#345678"))
        editor.setPalette(original)
        spin_box.ensurePolished()

        self.assertNotEqual(
            palette_color(editor.palette(), QPalette.ColorRole.Base), QColor("#345678")
        )
        spin_box.style().unpolish(spin_box)
        self.assertEqual(
            palette_color(editor.palette(), QPalette.ColorRole.Base), QColor("#345678")
        )

    def test_combo_popup_minimum_width_is_restored(self) -> None:
        combo_box = QComboBox()
        combo_box.addItems(["One", "Two"])
        combo_box.view().setMinimumWidth(37)
        combo_box.ensurePolished()

        self.assertGreaterEqual(combo_box.view().minimumWidth(), 120)
        combo_box.style().unpolish(combo_box)
        self.assertEqual(combo_box.view().minimumWidth(), 37)

    def test_combo_delegate_is_restored(self) -> None:
        combo_box = QComboBox()
        original = combo_box.view().itemDelegate()
        combo_box.ensurePolished()

        self.assertIsNot(combo_box.view().itemDelegate(), original)
        combo_box.style().unpolish(combo_box)
        self.assertIs(combo_box.view().itemDelegate(), original)

    def test_push_button_auto_default_is_restored(self) -> None:
        # In a dialog and outside a button box: on by Qt's rule, off by the style's.
        dialog = QDialog()
        button = QPushButton("Apply", QWidget(dialog))
        self.assertTrue(button.autoDefault())
        button.ensurePolished()

        self.assertFalse(button.autoDefault())
        button.style().unpolish(button)
        self.assertTrue(button.autoDefault())

    def test_auto_default_only_in_button_box(self) -> None:
        dialog = QDialog()
        parents = {
            "dialog": (dialog, False),
            "page": (QWidget(dialog), False),
            "button box": (QDialogButtonBox(dialog), True),
        }
        for name, (parent, auto_default) in parents.items():
            button = QPushButton("Apply", parent)
            button.ensurePolished()
            self.assertEqual(button.autoDefault(), auto_default, name)

    def test_bar_margins_are_restored(self) -> None:
        for widget in (QDockWidget(), KMultiTabBar()):
            with self.subTest(widget=type(widget).__name__):
                margins = QMargins(3, 4, 5, 6)
                widget.setContentsMargins(margins)
                widget.ensurePolished()

                self.assertNotEqual(widget.contentsMargins(), margins)
                widget.style().unpolish(widget)
                self.assertEqual(widget.contentsMargins(), margins)

    def test_translucency_is_restored(self) -> None:
        attributes = (
            Qt.WidgetAttribute.WA_TranslucentBackground,
            Qt.WidgetAttribute.WA_NoSystemBackground,
        )
        for widget in (QMenu(), QDockWidget()):
            with self.subTest(widget=type(widget).__name__):
                original = [widget.testAttribute(a) for a in attributes]
                widget.ensurePolished()

                self.assertTrue(widget.testAttribute(attributes[0]))
                widget.style().unpolish(widget)
                self.assertEqual(
                    [widget.testAttribute(a) for a in attributes], original
                )

    def test_calendar_frame_state_is_restored(self) -> None:
        calendar = QCalendarWidget()
        original = QPalette(calendar.palette())
        original.setColor(QPalette.ColorRole.Mid, QColor("#456789"))
        calendar.setPalette(original)
        calendar.setBackgroundRole(QPalette.ColorRole.Dark)
        calendar.setAutoFillBackground(False)
        self.assertIsNotNone(calendar.layout())
        calendar.layout().setContentsMargins(QMargins(3, 4, 5, 6))
        calendar.layout().setSpacing(7)
        calendar.ensurePolished()

        self.assertEqual(calendar.backgroundRole(), QPalette.ColorRole.Mid)
        self.assertTrue(calendar.autoFillBackground())
        self.assertEqual(calendar.layout().contentsMargins(), QMargins(1, 1, 1, 1))
        self.assertEqual(calendar.layout().spacing(), 1)
        calendar.style().unpolish(calendar)
        self.assertEqual(calendar.backgroundRole(), QPalette.ColorRole.Dark)
        self.assertFalse(calendar.autoFillBackground())
        self.assertEqual(calendar.layout().contentsMargins(), QMargins(3, 4, 5, 6))
        self.assertEqual(calendar.layout().spacing(), 7)
        self.assertEqual(
            palette_color(calendar.palette(), QPalette.ColorRole.Mid), QColor("#456789")
        )

    def test_calendar_navigation_roles_are_restored(self) -> None:
        navigation = QWidget()
        navigation.setObjectName("qt_calendar_navigationbar")
        navigation.setBackgroundRole(QPalette.ColorRole.Dark)
        navigation.setForegroundRole(QPalette.ColorRole.BrightText)
        navigation.ensurePolished()

        self.assertEqual(navigation.backgroundRole(), QPalette.ColorRole.Base)
        self.assertEqual(navigation.foregroundRole(), QPalette.ColorRole.Text)
        navigation.style().unpolish(navigation)
        self.assertEqual(navigation.backgroundRole(), QPalette.ColorRole.Dark)
        self.assertEqual(navigation.foregroundRole(), QPalette.ColorRole.BrightText)

    def test_entry_action_effect_is_removed(self) -> None:
        editor = QLineEdit()
        action_button = QToolButton(editor)
        action_button.setDefaultAction(QAction("Clear", action_button))
        action_button.ensurePolished()

        self.assertIsInstance(action_button.graphicsEffect(), QGraphicsOpacityEffect)
        action_button.style().unpolish(action_button)
        self.assertIsNone(action_button.graphicsEffect())

    def test_visual_focus_property_is_cleared(self) -> None:
        checkbox = QCheckBox("Option")
        checkbox.ensurePolished()
        focus_event = QFocusEvent(QEvent.Type.FocusIn, Qt.FocusReason.TabFocusReason)
        self.application.sendEvent(checkbox, focus_event)

        self.assertIs(checkbox.property("_bigAdwaitaButtonVisualFocus"), True)
        checkbox.style().unpolish(checkbox)
        self.assertIsNone(checkbox.property("_bigAdwaitaButtonVisualFocus"))

    def test_unpolish_forgets_menu_arrow_hover(self) -> None:
        fresh = QToolButton()
        fresh.ensurePolished()
        expected = menu_arrow_image(fresh, hovered=False)

        button = QToolButton()
        button.ensurePolished()
        menu_arrow_image(button, hovered=False)
        menu_arrow_image(button, hovered=True)
        # Long enough for the hover fade to finish at the default duration.
        QTest.qWait(600)
        button.style().unpolish(button)
        button.style().polish(button)

        self.assertTrue(
            menu_arrow_image(button, hovered=False) == expected,
            "a re-polished tool button draws its menu arrow with the old hover",
        )

    def test_splitter_proxy_waits_until_enabled(self) -> None:
        window = QMainWindow()
        splitter = QSplitter()
        splitter.addWidget(QWidget())
        splitter.addWidget(QWidget())
        window.setCentralWidget(splitter)
        window.show()
        self.addCleanup(window.close)
        self.assertEqual(splitter_proxies(window), [])

        self.addCleanup(reload_style_settings, self.application)
        reload_style_settings(self.application, "SplitterProxyEnabled=true\n")
        hover = QHoverEvent(
            QEvent.Type.HoverEnter, QPointF(1, 1), QPointF(1, 1), QPointF(-1, -1)
        )
        self.application.sendEvent(splitter.handle(1), hover)
        self.assertEqual(len(splitter_proxies(window)), 1)

    def test_contrast_scheme_stays_in_color_schemes(self) -> None:
        data_home = Path(os.environ["XDG_DATA_HOME"])
        schemes = data_home / "color-schemes"
        schemes.mkdir(parents=True, exist_ok=True)
        for path, window in (
            (schemes / "My Scheme.v2.colors", "1,2,3"),
            (schemes / "BreezeHighContrast.colors", "4,5,6"),
            (data_home / "Escape.colors", "7,8,9"),
        ):
            path.write_text(
                f"[Colors:Window]\nBackgroundNormal={window}\n", encoding="utf-8"
            )
        stock = palette_color(self.application.palette(), QPalette.ColorRole.Window)
        portal = portal_connection(self, "contrast-portal")
        self.addCleanup(set_portal_contrast, self, self.application, portal, high=False)
        self.addCleanup(reload_style_settings, self.application)
        set_portal_contrast(self, self.application, portal, high=True)

        cases = {
            "My Scheme.v2": QColor(1, 2, 3),
            "BreezeHighContrast": QColor(4, 5, 6),
            "../Escape": stock,
            "../color-schemes/My Scheme.v2": stock,
            str(data_home / "Escape"): stock,
        }
        for name, expected in cases.items():
            with self.subTest(name=name):
                reload_style_settings(
                    self.application, f"HighContrastColorScheme={name}\n"
                )
                window = palette_color(
                    self.application.palette(), QPalette.ColorRole.Window
                )
                self.assertEqual(window.name(), expected.name())


if __name__ == "__main__":
    main_on_private_bus()
