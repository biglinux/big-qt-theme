# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Regression checks for keyboard focus rings."""

from __future__ import annotations

import unittest

from PyQt6.QtCore import QEvent, QRect, Qt
from PyQt6.QtGui import QColor, QFocusEvent, QImage, QPainter, QPalette
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import (
    QAbstractItemView,
    QApplication,
    QFocusFrame,
    QFrame,
    QGraphicsWidget,
    QGroupBox,
    QListWidget,
    QPushButton,
    QStyle,
    QStyleOptionFocusRect,
    QTextEdit,
    QToolButton,
    QVBoxLayout,
    QWidget,
)
from style_under_test import big_application

BUTTON_VISUAL_FOCUS = "_bigAdwaitaButtonVisualFocus"


def shown_window(*children: QWidget) -> QWidget:
    window = QWidget()
    layout = QVBoxLayout(window)
    for child in children:
        layout.addWidget(child)
    window.show()
    window.activateWindow()
    if not QTest.qWaitForWindowActive(window):
        raise AssertionError("focus test window never became active")
    return window


def focus_frame_target() -> QWidget | None:
    for widget in QApplication.allWidgets():
        if isinstance(widget, QFocusFrame) and widget.isVisible():
            return widget.widget()
    return None


def rendered_focus_rect(
    option: QStyleOptionFocusRect, widget: QWidget | None
) -> QImage:
    image = QImage(option.rect.size(), QImage.Format.Format_ARGB32_Premultiplied)
    image.fill(QColor(0, 0, 0, 0))
    painter = QPainter(image)
    QApplication.style().drawPrimitive(
        QStyle.PrimitiveElement.PE_FrameFocusRect, option, painter, widget
    )
    painter.end()
    return image


def painted_pixels(image: QImage) -> int:
    return sum(
        1
        for y in range(image.height())
        for x in range(image.width())
        if image.pixelColor(x, y).alpha() > 0
    )


class AdwaitaFocusTest(unittest.TestCase):
    """Verify that each control shows one keyboard focus ring, kept across windows."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()

    def item_focus_option(
        self, view: QListWidget, *, selected: bool, keyboard: bool = True
    ) -> QStyleOptionFocusRect:
        option = QStyleOptionFocusRect()
        option.initFrom(view)
        option.rect = QRect(0, 0, 120, 28)
        option.state |= QStyle.StateFlag.State_HasFocus | QStyle.StateFlag.State_Enabled
        if selected:
            option.state |= QStyle.StateFlag.State_Selected
        # The last input decides; Qt's flag is left as Qt leaves it after a click.
        option.state |= QStyle.StateFlag.State_KeyboardFocusChange
        if keyboard:
            QTest.keyClick(view, Qt.Key.Key_Down)
        else:
            QTest.mouseClick(view.viewport(), Qt.MouseButton.LeftButton)
        return option

    def test_focus_frame_only_for_ringless_controls(self) -> None:
        framed_text = QTextEdit()
        frameless_text = QTextEdit()
        frameless_text.setFrameShape(QFrame.Shape.NoFrame)
        checkable_group = QGroupBox("Checkable")
        checkable_group.setCheckable(True)
        plain_group = QGroupBox("Plain")
        plain_group.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
        tool_button = QToolButton()
        tool_button.setText("Tool")
        cases = (
            ("push button", QPushButton("Push"), False),
            ("tool button", tool_button, False),
            ("framed text edit", framed_text, False),
            ("checkable group box", checkable_group, False),
            ("frameless text edit", frameless_text, True),
            ("plain group box", plain_group, True),
        )
        window = shown_window(*(widget for _, widget, _ in cases))
        for name, widget, wears_frame in cases:
            with self.subTest(widget=name):
                widget.clearFocus()
                widget.setFocus(Qt.FocusReason.TabFocusReason)
                QApplication.processEvents()
                self.assertIs(widget, QApplication.focusWidget())
                self.assertIs(focus_frame_target(), widget if wears_frame else None)
        window.close()

    def test_keyboard_focus_survives_reactivation(self) -> None:
        button = QPushButton("Keep")
        window = shown_window(button)
        button.clearFocus()
        button.setFocus(Qt.FocusReason.TabFocusReason)
        QApplication.processEvents()
        self.assertTrue(button.property(BUTTON_VISUAL_FOCUS))

        other = shown_window(QPushButton("Other"))
        window.activateWindow()
        self.assertTrue(QTest.qWaitForWindowActive(window))
        self.assertIs(button, QApplication.focusWidget())
        self.assertTrue(button.property(BUTTON_VISUAL_FOCUS))

        for reason in (
            Qt.FocusReason.ActiveWindowFocusReason,
            Qt.FocusReason.PopupFocusReason,
            Qt.FocusReason.MenuBarFocusReason,
        ):
            with self.subTest(reason=reason.name):
                for event_type in (QEvent.Type.FocusOut, QEvent.Type.FocusIn):
                    QApplication.sendEvent(button, QFocusEvent(event_type, reason))
                    self.assertTrue(button.property(BUTTON_VISUAL_FOCUS))

        QApplication.sendEvent(
            button, QFocusEvent(QEvent.Type.FocusIn, Qt.FocusReason.MouseFocusReason)
        )
        self.assertFalse(button.property(BUTTON_VISUAL_FOCUS))
        other.close()
        window.close()

    def test_current_row_rings_only_after_keyboard_focus(self) -> None:
        # As GTK's focus-visible: the keyboard moved the focus, in any selection
        # mode and on a selected row too; a click shows only the selection.
        view = QListWidget()
        for mode in (
            QAbstractItemView.SelectionMode.SingleSelection,
            QAbstractItemView.SelectionMode.ExtendedSelection,
            QAbstractItemView.SelectionMode.MultiSelection,
            QAbstractItemView.SelectionMode.ContiguousSelection,
        ):
            view.setSelectionMode(mode)
            for selected in (False, True):
                for keyboard in (False, True):
                    with self.subTest(
                        mode=mode.name, selected=selected, keyboard=keyboard
                    ):
                        option = self.item_focus_option(
                            view, selected=selected, keyboard=keyboard
                        )
                        image = rendered_focus_rect(option, view)
                        self.assertEqual(painted_pixels(image) > 0, keyboard)

    def test_modifier_alone_keeps_the_ring_off(self) -> None:
        # Ctrl for a zoom by wheel, after a click, moves nothing.
        view = QListWidget()
        option = self.item_focus_option(view, selected=False, keyboard=False)
        QTest.keyClick(view, Qt.Key.Key_Control)
        self.assertEqual(painted_pixels(rendered_focus_rect(option, view)), 0)

    def test_dolphin_row_rings_after_keyboard_without_qt_flag(self) -> None:
        # Dolphin's item views never set State_KeyboardFocusChange.
        view = QListWidget()
        graphics_item = QGraphicsWidget()
        for keyboard in (False, True):
            with self.subTest(keyboard=keyboard):
                option = self.item_focus_option(
                    view, selected=False, keyboard=keyboard
                )
                option.state &= ~QStyle.StateFlag.State_KeyboardFocusChange
                option.styleObject = graphics_item
                image = rendered_focus_rect(option, None)
                self.assertEqual(painted_pixels(image) > 0, keyboard)

    def test_ring_takes_the_accent(self) -> None:
        # libadwaita rings focus in the accent; a scheme's own focus colour,
        # such as Breeze's light blue, reads at 2.5:1 on white.
        view = QListWidget()
        option = self.item_focus_option(view, selected=False)
        option.palette.setColor(QPalette.ColorRole.Accent, QColor("#c01c28"))
        image = rendered_focus_rect(option, view)
        ring = max(
            (
                image.pixelColor(x, y)
                for y in range(image.height())
                for x in range(image.width())
            ),
            key=QColor.alpha,
        )
        self.assertGreater(ring.red(), 150, ring.name())
        self.assertLess(ring.blue(), 80, ring.name())

    def test_item_views_share_one_ring(self) -> None:
        view = QListWidget()
        view_ring = rendered_focus_rect(
            self.item_focus_option(view, selected=False), view
        )
        self.assertGreater(painted_pixels(view_ring), 0)

        graphics_item = QGraphicsWidget()
        for name, style_object, selected in (
            ("graphics item", graphics_item, False),
            ("selected graphics item", graphics_item, True),
            ("styled view", view, False),
        ):
            with self.subTest(source=name):
                option = self.item_focus_option(view, selected=selected)
                option.styleObject = style_object
                self.assertEqual(rendered_focus_rect(option, None), view_ring)


if __name__ == "__main__":
    unittest.main()
