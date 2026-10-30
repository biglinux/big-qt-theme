# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Verify that Adwaita polish mutations are owned and fully reversible."""

from __future__ import annotations

import os
import unittest

from PyQt6.QtCore import QEvent, QMargins, Qt
from PyQt6.QtGui import QAction, QColor, QFocusEvent, QPalette
from PyQt6.QtWidgets import (
    QApplication,
    QCalendarWidget,
    QCheckBox,
    QComboBox,
    QGraphicsOpacityEffect,
    QLineEdit,
    QSpinBox,
    QToolButton,
    QWidget,
)


def palette_color(palette: QPalette, role: QPalette.ColorRole) -> QColor:
    return palette.color(QPalette.ColorGroup.Active, role)


class AdwaitaLifecycleTest(unittest.TestCase):
    """Exercise every Adwaita-only widget mutation through unpolish()."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = QApplication.instance() or QApplication([])
        cls.is_adwaita = os.environ["EXPECTED_ADWAITA"] == "1"
        if cls.application.style().objectName().lower() != "klassy":
            raise AssertionError("test requires the Klassy plugin under validation")

    def test_line_edit_palette_is_restored(self) -> None:
        editor = QLineEdit()
        original = QPalette(editor.palette())
        original.setColor(QPalette.ColorRole.Base, QColor("#123456"))
        original.setColor(QPalette.ColorRole.PlaceholderText, QColor("#abcdef"))
        editor.setPalette(original)
        editor.ensurePolished()

        self.assertEqual(
            palette_color(editor.palette(), QPalette.ColorRole.Base)
            != QColor("#123456"),
            self.is_adwaita,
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

        self.assertEqual(
            palette_color(editor.palette(), QPalette.ColorRole.Base)
            != QColor("#345678"),
            self.is_adwaita,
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

        if self.is_adwaita:
            self.assertGreaterEqual(combo_box.view().minimumWidth(), 120)
        else:
            self.assertEqual(combo_box.view().minimumWidth(), 37)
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

        if self.is_adwaita:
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

        if self.is_adwaita:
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

        self.assertEqual(
            isinstance(action_button.graphicsEffect(), QGraphicsOpacityEffect),
            self.is_adwaita,
        )
        action_button.style().unpolish(action_button)
        self.assertIsNone(action_button.graphicsEffect())

    def test_visual_focus_property_is_cleared(self) -> None:
        checkbox = QCheckBox("Option")
        checkbox.ensurePolished()
        focus_event = QFocusEvent(QEvent.Type.FocusIn, Qt.FocusReason.TabFocusReason)
        self.application.sendEvent(checkbox, focus_event)

        self.assertEqual(
            checkbox.property("_klassyAdwaitaButtonVisualFocus") is True,
            self.is_adwaita,
        )
        checkbox.style().unpolish(checkbox)
        self.assertIsNone(checkbox.property("_klassyAdwaitaButtonVisualFocus"))


if __name__ == "__main__":
    unittest.main()
