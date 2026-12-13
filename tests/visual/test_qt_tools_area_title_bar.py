# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""The menu and tool bars continue the title bar a scheme gives KWin in [WM]."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

from PyQt6.QtGui import QColor, QPalette
from PyQt6.QtWidgets import QMainWindow

# A scheme without a header colour set, as the BigLinux ones: KWin paints the
# title bar in its [WM] colours, which differ between active and inactive.
ACTIVE_BAR = QColor(46, 46, 50)
INACTIVE_BAR = QColor(40, 40, 44)
ACTIVE_TEXT = QColor(255, 255, 255)
INACTIVE_TEXT = QColor(156, 156, 157)
KDEGLOBALS = Path(os.environ["XDG_CONFIG_HOME"]) / "kdeglobals"
KDEGLOBALS.write_text(
    KDEGLOBALS.read_text(encoding="utf-8")
    + "[WM]\n"
    + f"activeBackground={ACTIVE_BAR.red()},{ACTIVE_BAR.green()},{ACTIVE_BAR.blue()}\n"
    + f"inactiveBackground={INACTIVE_BAR.red()},{INACTIVE_BAR.green()},{INACTIVE_BAR.blue()}\n"
    + f"activeForeground={ACTIVE_TEXT.red()},{ACTIVE_TEXT.green()},{ACTIVE_TEXT.blue()}\n"
    + f"inactiveForeground={INACTIVE_TEXT.red()},{INACTIVE_TEXT.green()},{INACTIVE_TEXT.blue()}\n",
    encoding="utf-8",
)

from style_under_test import big_application


class ToolsAreaTitleBarTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()

    def test_bars_follow_title_bar_in_both_states(self) -> None:
        window = QMainWindow()
        window.menuBar().addMenu("File")
        toolbar = window.addToolBar("Tools")
        toolbar.addAction("New")
        window.ensurePolished()
        for bar in (window.menuBar(), toolbar):
            palette = bar.palette()
            with self.subTest(bar=type(bar).__name__):
                self.assertEqual(palette.color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window), ACTIVE_BAR)
                self.assertEqual(palette.color(QPalette.ColorGroup.Inactive, QPalette.ColorRole.Window), INACTIVE_BAR)
                self.assertEqual(palette.color(QPalette.ColorGroup.Active, QPalette.ColorRole.WindowText), ACTIVE_TEXT)
                self.assertEqual(palette.color(QPalette.ColorGroup.Inactive, QPalette.ColorRole.WindowText), INACTIVE_TEXT)


if __name__ == "__main__":
    unittest.main()
