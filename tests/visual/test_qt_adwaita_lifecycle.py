# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Verify that Adwaita polish mutations are owned and fully reversible."""

from __future__ import annotations

import unittest

from PyQt6.QtCore import QEvent, QMargins, QRect, Qt
from PyQt6.QtGui import QAction, QColor, QFocusEvent, QImage, QPainter, QPalette
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import (
    QApplication,
    QCalendarWidget,
    QCheckBox,
    QComboBox,
    QGraphicsOpacityEffect,
    QLineEdit,
    QSpinBox,
    QStyle,
    QStyleOptionToolButton,
    QToolButton,
    QWidget,
)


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


if __name__ == "__main__":
    unittest.main()
