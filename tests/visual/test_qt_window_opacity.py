# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Window and sidebar opacity: what shows through a Klassy window."""

from __future__ import annotations

import os
import unittest

from PyQt6.QtCore import Qt
from PyQt6.QtGui import QColor
from PyQt6.QtWidgets import QApplication, QDialog, QListWidget, QMainWindow


class KFilePlacesView(QListWidget):
    """Expose the KDE Places sidebar class used by Dolphin and file dialogs."""


class WindowOpacityTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = QApplication.instance() or QApplication([])
        cls.translucent = os.environ["EXPECTED_TRANSLUCENT"] == "1"

    def test_windows_take_an_alpha_channel_before_creation(self) -> None:
        for window in (QMainWindow(), QDialog()):
            window.ensurePolished()
            translucent = window.testAttribute(Qt.WidgetAttribute.WA_TranslucentBackground)
            self.assertEqual(translucent, self.translucent, type(window).__name__)

    def test_window_background_paints_its_opacity(self) -> None:
        window = QMainWindow()
        window.resize(200, 120)
        window.ensurePolished()

        alpha = window.grab().toImage().pixelColor(100, 60).alpha()

        self.assertEqual(alpha, 153 if self.translucent else 255)

    def test_sidebar_shows_its_own_opacity_over_the_window(self) -> None:
        window = QMainWindow()
        side_panel = KFilePlacesView()
        palette = side_panel.viewport().palette()
        palette.setColor(side_panel.viewport().backgroundRole(), Qt.GlobalColor.transparent)
        side_panel.viewport().setPalette(palette)
        window.setCentralWidget(side_panel)
        window.resize(200, 120)
        window.ensurePolished()

        fill = window.grab().toImage().pixelColor(100, 100)

        expected = QColor(200, 210, 230, 204 if self.translucent else 255)
        self.assertEqual(fill.alpha(), expected.alpha())


if __name__ == "__main__":
    unittest.main()
