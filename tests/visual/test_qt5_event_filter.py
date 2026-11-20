# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""The Qt 5 style sees the events of widgets it never registered."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

from PyQt5.QtCore import QEvent, Qt
from PyQt5.QtGui import QColor, QFocusEvent, QPalette
from PyQt5.QtWidgets import QApplication, QLineEdit, QWidget

BASE = QColor(255, 255, 255)
TEXT = QColor(0, 0, 0)
SELECTION = QColor(0, 90, 220)


def selection(editor: QLineEdit) -> QColor:
    return editor.palette().color(QPalette.Active, QPalette.Highlight)


class Qt5EventFilterTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = QApplication.instance() or QApplication([])
        if cls.application.style().objectName().lower() != "big":
            raise AssertionError("test requires the style plugin under validation")
        styles = Path(os.environ["STYLE_PLUGIN_ROOT"], "styles")
        with open("/proc/self/maps", encoding="utf-8") as maps:
            mapped = {Path(line.split()[5]) for line in maps if len(line.split()) == 6}
        if not any(path.parent == styles for path in mapped):
            raise AssertionError(f"the Big style did not load from {styles}")

    def test_selection_follows_focus(self) -> None:
        palette = QPalette()
        palette.setColor(QPalette.Base, BASE)
        palette.setColor(QPalette.Text, TEXT)
        palette.setColor(QPalette.Highlight, SELECTION)
        window = QWidget()
        editor = QLineEdit(window)
        editor.setPalette(palette)
        editor.ensurePolished()
        unfocused = selection(editor)

        QApplication.sendEvent(editor, QFocusEvent(QEvent.FocusIn, Qt.TabFocusReason))
        focused = selection(editor)
        # Focused, the selection tints toward the accent; unfocused, toward the text.
        self.assertGreater(focused.blue(), focused.red(), focused.name())
        self.assertNotEqual(focused, unfocused)

        QApplication.sendEvent(editor, QFocusEvent(QEvent.FocusOut, Qt.TabFocusReason))
        self.assertEqual(selection(editor), unfocused)


if __name__ == "__main__":
    unittest.main()
