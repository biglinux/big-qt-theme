# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Window and sidebar opacity: what shows through a window."""

from __future__ import annotations

import os
import unittest

from PyQt6.QtCore import Qt
from PyQt6.QtGui import QColor, QPalette
from PyQt6.QtWidgets import QDialog, QListWidget, QMainWindow
from style_under_test import big_application


class KFilePlacesView(QListWidget):
    """Expose the KDE Places sidebar class used by Dolphin and file dialogs."""


class WindowOpacityTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.translucent = os.environ["EXPECTED_TRANSLUCENT"] == "1"

    def test_windows_take_an_alpha_channel_before_creation(self) -> None:
        for window in (QMainWindow(), QDialog()):
            window.ensurePolished()
            translucent = window.testAttribute(
                Qt.WidgetAttribute.WA_TranslucentBackground
            )
            self.assertEqual(translucent, self.translucent, type(window).__name__)

    def test_window_background_paints_its_opacity(self) -> None:
        window = QMainWindow()
        window.resize(200, 120)
        window.ensurePolished()

        alpha = window.grab().toImage().pixelColor(100, 60).alpha()

        self.assertEqual(alpha, 153 if self.translucent else 255)

    def test_maximised_bars_keep_window_opacity(self) -> None:
        window = QMainWindow()
        window.menuBar().addMenu("File")
        window.addToolBar("Tools").addAction("New")
        window.resize(200, 120)
        window.showMaximized()
        self.application.processEvents()

        alpha = window.grab().toImage().pixelColor(100, 5).alpha()

        self.assertEqual(alpha, 153 if self.translucent else 255)
        window.close()

    def test_sidebar_shows_its_own_opacity(self) -> None:
        window = QMainWindow()
        side_panel = KFilePlacesView()
        palette = side_panel.viewport().palette()
        palette.setColor(
            side_panel.viewport().backgroundRole(), Qt.GlobalColor.transparent
        )
        side_panel.viewport().setPalette(palette)
        window.setCentralWidget(side_panel)
        window.resize(200, 120)
        window.ensurePolished()

        fill = window.grab().toImage().pixelColor(100, 100)

        expected = QColor(200, 210, 230, 204 if self.translucent else 255)
        self.assertEqual(fill.alpha(), expected.alpha())

    def test_places_section_titles_read_on_any_desktop(self) -> None:
        window = QMainWindow()
        side_panel = KFilePlacesView()
        window.setCentralWidget(side_panel)
        window.ensurePolished()
        side_panel.ensurePolished()
        palette = side_panel.palette()

        sidebar = (200, 210, 230)
        alpha = 0.8 if self.translucent else 1.0
        for group in (QPalette.ColorGroup.Active, QPalette.ColorGroup.Inactive):
            text = palette.color(group, QPalette.ColorRole.WindowText)
            window_color = palette.color(group, QPalette.ColorRole.Window)
            # KFilePlacesViewDelegate::mixedColor(WindowText, Window, 60).
            title = tuple(
                (t * 60 + w * 40) // 100
                for t, w in zip(text.getRgb()[:3], window_color.getRgb()[:3])
            )
            for desktop in ((0, 0, 0), (255, 255, 255)):
                background = tuple(
                    alpha * s + (1 - alpha) * d for s, d in zip(sidebar, desktop)
                )
                self.assertGreaterEqual(
                    contrast(title, background), 4.5, (group, desktop)
                )


def contrast(first: tuple[float, ...], second: tuple[float, ...]) -> float:
    """WCAG 2 contrast ratio of two sRGB colours given in 0-255."""

    def luminance(rgb: tuple[float, ...]) -> float:
        linear = [
            v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4
            for v in (c / 255 for c in rgb)
        ]
        return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]

    low, high = sorted((luminance(first), luminance(second)))
    return (high + 0.05) / (low + 0.05)


if __name__ == "__main__":
    unittest.main()
