# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Regression checks for keyboard focus rings."""

from __future__ import annotations

import unittest

from PyQt6.QtCore import Qt
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import (
    QApplication,
    QFocusFrame,
    QFrame,
    QGroupBox,
    QPushButton,
    QTextEdit,
    QToolButton,
    QVBoxLayout,
    QWidget,
)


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


class AdwaitaFocusTest(unittest.TestCase):
    """Verify that each control shows one keyboard focus ring, kept across windows."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = QApplication.instance() or QApplication([])
        if cls.application.style().objectName().lower() != "big":
            raise AssertionError("test requires the style plugin under validation")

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


if __name__ == "__main__":
    unittest.main()
