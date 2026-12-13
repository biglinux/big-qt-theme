# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""The menu and tool bars, and windows without them, continue the title bar a scheme gives KWin in [WM]."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

from PyQt6.QtCore import QPoint, Qt
from PyQt6.QtGui import QColor, QPalette
from PyQt6.QtWidgets import QApplication, QDialog, QLabel, QLineEdit, QMainWindow, QToolBar, QVBoxLayout, QWidget

# A scheme without a header colour set, as the BigLinux ones: KWin paints the
# title bar in its [WM] colours, which differ between active and inactive.
ACTIVE_BAR = QColor(46, 46, 50)
INACTIVE_BAR = QColor(40, 40, 44)
ACTIVE_TEXT = QColor(255, 255, 255)
INACTIVE_TEXT = QColor(156, 156, 157)
# A dark window whose text reads on the bar, as BigLinux Dark's.
WINDOW = QColor(34, 34, 38)
KDEGLOBALS = Path(os.environ["XDG_CONFIG_HOME"]) / "kdeglobals"
KDEGLOBALS.write_text(
    KDEGLOBALS.read_text(encoding="utf-8")
    + "[Colors:Window]\n"
    + f"BackgroundNormal={WINDOW.red()},{WINDOW.green()},{WINDOW.blue()}\n"
    + "ForegroundNormal=255,255,255\n"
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
                for role in (QPalette.ColorRole.WindowText, QPalette.ColorRole.ButtonText, QPalette.ColorRole.Text):
                    self.assertEqual(palette.color(QPalette.ColorGroup.Active, role), ACTIVE_TEXT, role)
                    self.assertEqual(palette.color(QPalette.ColorGroup.Inactive, role), INACTIVE_TEXT, role)

    def test_side_bar_continues_title_bar(self) -> None:
        window = QMainWindow()
        side = QToolBar("Side")
        side.addAction("New")
        window.addToolBar(Qt.ToolBarArea.LeftToolBarArea, side)
        window.setCentralWidget(QWidget())
        window.resize(400, 300)
        window.show()
        self.addCleanup(window.close)
        self.assertFalse(window.isActiveWindow())
        self.assertEqual(side.palette().color(QPalette.ColorGroup.Inactive, QPalette.ColorRole.Window), INACTIVE_BAR)
        image = window.grab().toImage()
        below_actions = side.mapTo(window, side.rect().bottomLeft()) + QPoint(side.width() // 2, -4)
        self.assertEqual(image.pixelColor(below_actions).rgb(), INACTIVE_BAR.rgb())

    def test_field_lies_on_inactive_bar(self) -> None:
        window = QMainWindow()
        toolbar = window.addToolBar("Tools")
        field = QLineEdit()
        field.setFixedWidth(160)
        toolbar.addWidget(field)
        window.resize(400, 120)
        window.show()
        self.addCleanup(window.close)
        self.assertFalse(window.isActiveWindow())
        image = field.grab().toImage()
        # As GTK's field in a header bar out of focus: 10 % of the bar's text
        # over the bar, the text itself faded by the scheme.
        expected = [round(bar + 0.1 * (text - bar)) for bar, text in zip(INACTIVE_BAR.getRgb()[:3], INACTIVE_TEXT.getRgb()[:3])]
        actual = image.pixelColor(image.width() - 8, image.height() // 2).getRgb()[:3]
        for channel, want in zip(actual, expected):
            self.assertLessEqual(abs(channel - want), 1, (actual, expected))

    def test_window_without_bars_takes_title_bar(self) -> None:
        for window in (QDialog(), QWidget()):
            with self.subTest(window=type(window).__name__):
                QVBoxLayout(window).addWidget(QLabel("Body"))
                window.show()
                self.addCleanup(window.close)
                palette = window.palette()
                self.assertEqual(palette.color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window), ACTIVE_BAR)
                self.assertEqual(palette.color(QPalette.ColorGroup.Inactive, QPalette.ColorRole.Window), INACTIVE_BAR)

    def test_window_in_own_palette_keeps_it(self) -> None:
        window = QWidget()
        palette = window.palette()
        own = QColor(18, 52, 86)
        palette.setColor(QPalette.ColorRole.Window, own)
        window.setPalette(palette)
        window.show()
        self.addCleanup(window.close)
        self.assertEqual(window.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window), own)
        self.assertEqual(window.palette().color(QPalette.ColorGroup.Inactive, QPalette.ColorRole.Window), own)

    def test_palette_set_after_show_is_kept(self) -> None:
        for window in (QDialog(), QWidget()):
            with self.subTest(window=type(window).__name__):
                window.show()
                self.addCleanup(window.close)
                self.assertEqual(window.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window), ACTIVE_BAR)
                palette = window.palette()
                own = QColor(18, 52, 86)
                palette.setColor(QPalette.ColorRole.Window, own)
                window.setPalette(palette)
                window.hide()
                window.show()
                self.assertEqual(window.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window), own)

    def test_bar_shown_later_gives_window_back(self) -> None:
        dialog = QDialog()
        layout = QVBoxLayout(dialog)
        bar = QToolBar()
        layout.addWidget(bar)
        layout.addWidget(QLabel("Body"))
        bar.hide()
        dialog.show()
        self.addCleanup(dialog.close)
        self.assertEqual(dialog.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window), ACTIVE_BAR)
        bar.show()
        self.assertEqual(dialog.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window), WINDOW)
        bar.hide()
        self.assertEqual(dialog.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window), ACTIVE_BAR)

    def test_unreadable_tone_keeps_window(self) -> None:
        # Dark text a program set reads on its window, not on the dark bar.
        window = QWidget()
        palette = window.palette()
        palette.setColor(QPalette.ColorRole.WindowText, QColor(32, 32, 32))
        window.setPalette(palette)
        window.show()
        self.addCleanup(window.close)
        self.assertEqual(window.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window), WINDOW)

    def test_unreadable_inactive_tone_keeps_window(self) -> None:
        # Text that reads on the active bar but not on the inactive one.
        window = QWidget()
        palette = window.palette()
        palette.setColor(QPalette.ColorGroup.Inactive, QPalette.ColorRole.WindowText, QColor(32, 32, 32))
        window.setPalette(palette)
        window.show()
        self.addCleanup(window.close)
        self.assertEqual(window.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window), WINDOW)

    def test_dialog_with_bars_keeps_window(self) -> None:
        dialog = QDialog()
        layout = QVBoxLayout(dialog)
        layout.addWidget(QToolBar())
        layout.addWidget(QLabel("Body"))
        dialog.show()
        self.addCleanup(dialog.close)
        window = QApplication.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window)
        self.assertNotEqual(window, ACTIVE_BAR)
        self.assertEqual(dialog.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window), window)


if __name__ == "__main__":
    unittest.main()
