# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Where a main window's docked sidebar and its content sit."""

from __future__ import annotations

import os
import unittest

from PyQt6.QtCore import Qt
from PyQt6.QtWidgets import QDockWidget, QListWidget, QMainWindow, QTabWidget, QWidget
from style_under_test import big_application

PLANE = (207, 211, 218)
SIDEBAR = (200, 210, 230)
VIEW = (252, 253, 255)
GAP = 6


class KFilePlacesView(QListWidget):
    """Expose the KDE Places sidebar class used by Dolphin and file dialogs."""


class LayoutTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.floating = os.environ["EXPECTED_LAYOUT"] == "floating"
        window = QMainWindow()
        sidebar = KFilePlacesView()
        palette = sidebar.viewport().palette()
        palette.setColor(
            sidebar.viewport().backgroundRole(), Qt.GlobalColor.transparent
        )
        sidebar.viewport().setPalette(palette)
        dock = QDockWidget()
        dock.setTitleBarWidget(QWidget())
        dock.setWidget(sidebar)
        window.addDockWidget(Qt.DockWidgetArea.LeftDockWidgetArea, dock)
        content = QTabWidget()
        content.addTab(QWidget(), "page")
        content.tabBar().hide()
        window.setCentralWidget(content)
        window.resize(400, 300)
        window.show()
        cls.application.processEvents()
        cls.window = window
        cls.dock = dock
        cls.image = window.grab().toImage()

    @classmethod
    def tearDownClass(cls) -> None:
        cls.window.close()

    def pixel(self, x: int, y: int) -> tuple[int, int, int]:
        color = self.image.pixelColor(x, y)
        return color.red(), color.green(), color.blue()

    def test_sidebar_meets_window_edge(self) -> None:
        if self.floating:
            self.skipTest("floating keeps a gap")
        middle = self.dock.geometry().center().y()

        self.assertEqual(self.pixel(0, middle), SIDEBAR)

    def test_floating_sidebar_is_rounded_card(self) -> None:
        if not self.floating:
            self.skipTest("integrated draws no card")
        middle = self.dock.geometry().center()
        bottom = self.window.height() - 1 - GAP

        self.assertEqual(self.pixel(0, middle.y()), PLANE)
        self.assertEqual(self.pixel(GAP - 2, middle.y()), PLANE)
        self.assertEqual(self.pixel(GAP + 1, middle.y()), SIDEBAR)
        self.assertEqual(self.pixel(middle.x(), bottom), SIDEBAR)
        self.assertEqual(self.pixel(middle.x(), bottom + 3), PLANE)
        # The outer corner is round: its very corner pixel is not the card's.
        self.assertNotEqual(self.pixel(GAP, bottom), SIDEBAR)

    def test_floating_cards_end_together(self) -> None:
        if not self.floating:
            self.skipTest("integrated draws no card")
        content = self.window.centralWidget().geometry()
        bottom = self.window.height() - 1 - GAP

        self.assertEqual(self.pixel(content.center().x(), content.center().y()), VIEW)
        self.assertEqual(self.pixel(content.center().x(), bottom), VIEW)
        self.assertEqual(self.pixel(content.center().x(), bottom + 3), PLANE)
        self.assertEqual(
            self.pixel(self.window.width() - 3, content.center().y()), PLANE
        )


if __name__ == "__main__":
    unittest.main()
