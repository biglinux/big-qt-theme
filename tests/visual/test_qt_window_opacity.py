# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Window and sidebar opacity: what shows through a window."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

from color_metrics import contrast_ratio
from PyQt6.QtCore import QMetaObject, Qt
from PyQt6.QtGui import QColor, QPalette
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import (
    QDialog,
    QListWidget,
    QMainWindow,
    QMenu,
    QVBoxLayout,
    QWidget,
)
from style_under_test import big_application


def configured_sidebar_alpha() -> int:
    """The alpha of SidebarBackground in the style configuration under test."""
    config = Path(os.environ["XDG_CONFIG_HOME"], "big-qt-themerc")
    for line in config.read_text(encoding="utf-8").splitlines():
        if line.startswith("SidebarBackground="):
            channels = line.split("=", 1)[1].split(",")
            return int(channels[3]) if len(channels) == 4 else 255
    raise AssertionError(f"no SidebarBackground in {config}")


SIDEBAR_ALPHA = configured_sidebar_alpha()
# Read by the stand-in compositor, offscreen_window_effects.cpp.
NO_BLUR = "BIG_QT_THEME_TEST_NO_BLUR"


class KFilePlacesView(QListWidget):
    """Expose the KDE Places sidebar class used by Dolphin and file dialogs."""


class WindowOpacityTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.translucent = os.environ["EXPECTED_TRANSLUCENT"] == "1"
        # Without blur a translucent window keeps its alpha channel, painted opaque.
        cls.see_through = cls.translucent and os.environ["EXPECTED_BLUR"] == "1"

    def test_windows_get_alpha_before_creation(self) -> None:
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

        self.assertEqual(alpha, 153 if self.see_through else 255)

    def _window_with_view_and_status_bar(self, polish_first: bool):
        class DolphinStatusBar(QWidget):
            pass

        window = QMainWindow()
        if polish_first:
            # Polished first, as a program's window is, it takes its alpha channel.
            window.ensurePolished()
        central = QWidget()
        layout = QVBoxLayout(central)
        view = QListWidget()
        cleared = QListWidget()
        # A view whose program clears its viewport, as Dolphin's Folders panel.
        cleared.viewport().setAutoFillBackground(False)
        status = DolphinStatusBar()
        for widget in (view, cleared, status):
            layout.addWidget(widget)
        window.setCentralWidget(central)
        window.resize(240, 260)
        window.show()
        self.application.processEvents()
        return window, view, cleared, status

    def _set_window_opacity(self, stock: str, percent: int) -> None:
        config = Path(os.environ["XDG_CONFIG_HOME"], "big-qt-themerc")
        config.write_text(
            stock.replace("WindowOpacity=60\n", f"WindowOpacity={percent}\n"),
            encoding="utf-8",
        )
        QMetaObject.invokeMethod(self.application.style(), "configurationChanged")
        self.application.processEvents()

    def test_view_and_status_bar_follow_a_window_turning_opaque(self) -> None:
        # A shown window keeps its alpha channel; at 100% its file view fills
        # its viewport again and Dolphin's status bar takes the view's fill, and
        # both step back when it turns translucent. A viewport its program
        # cleared stays clear.
        if not self.see_through:
            self.skipTest("only a window that shows through changes here")
        config = Path(os.environ["XDG_CONFIG_HOME"], "big-qt-themerc")
        stock = config.read_text(encoding="utf-8")
        window, view, cleared, status = self._window_with_view_and_status_bar(True)
        try:
            self.assertFalse(view.viewport().autoFillBackground())
            self.assertFalse(status.autoFillBackground())
            self._set_window_opacity(stock, 100)
            self.assertTrue(view.viewport().autoFillBackground())
            self.assertFalse(cleared.viewport().autoFillBackground())
            self.assertTrue(status.autoFillBackground())
            self._set_window_opacity(stock, 60)
            self.assertFalse(view.viewport().autoFillBackground())
            self.assertFalse(status.autoFillBackground())
        finally:
            config.write_text(stock, encoding="utf-8")
            QMetaObject.invokeMethod(self.application.style(), "configurationChanged")
            self.application.processEvents()
            window.close()

    def test_window_without_alpha_keeps_its_view_filled(self) -> None:
        # A window built without its alpha channel stays opaque: its view keeps
        # its own fill and Dolphin's status bar the view's.
        if not self.see_through:
            self.skipTest("only translucent settings could clear a view here")
        window, view, cleared, status = self._window_with_view_and_status_bar(False)
        try:
            if window.testAttribute(Qt.WidgetAttribute.WA_TranslucentBackground):
                self.skipTest("this window took its alpha channel")
            self.assertTrue(view.viewport().autoFillBackground())
            self.assertTrue(status.autoFillBackground())
        finally:
            window.close()

    def test_maximised_bars_keep_window_opacity(self) -> None:
        window = QMainWindow()
        window.menuBar().addMenu("File")
        window.addToolBar("Tools").addAction("New")
        window.resize(200, 120)
        window.showMaximized()
        self.application.processEvents()

        alpha = window.grab().toImage().pixelColor(100, 5).alpha()

        self.assertEqual(alpha, 153 if self.see_through else 255)
        window.close()

    def test_exposed_window_asks_for_blur_again(self) -> None:
        def shown_window_alpha() -> int:
            window = QMainWindow()
            window.resize(200, 120)
            window.ensurePolished()
            window.show()
            self.assertTrue(QTest.qWaitForWindowExposed(window))
            self.application.processEvents()
            alpha = window.grab().toImage().pixelColor(100, 60).alpha()
            window.close()
            return alpha

        def offer_blur(offered: bool) -> None:
            if offered:
                os.environ.pop(NO_BLUR, None)
            else:
                os.environ[NO_BLUR] = "1"

        blur = os.environ["EXPECTED_BLUR"] == "1"
        self.addCleanup(shown_window_alpha)
        self.addCleanup(offer_blur, blur)
        offer_blur(not blur)

        # An opaque window stays opaque whatever the compositor offers.
        see_through = self.translucent and not blur
        self.assertEqual(shown_window_alpha(), 153 if see_through else 255)

    def test_menu_paints_its_opacity(self) -> None:
        menu = QMenu()
        menu.addAction("Open")
        menu.ensurePolished()

        image = menu.grab().toImage()
        alpha = image.pixelColor(image.width() // 2, image.height() // 2).alpha()

        self.assertEqual(alpha, 153 if self.see_through else 255)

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

        expected = QColor(200, 210, 230, 204 if self.see_through else 255)
        self.assertEqual(fill.alpha(), expected.alpha())

    def test_places_titles_read_on_any_desktop(self) -> None:
        window = QMainWindow()
        side_panel = KFilePlacesView()
        window.setCentralWidget(side_panel)
        window.ensurePolished()
        side_panel.ensurePolished()
        palette = side_panel.palette()

        sidebar = (200, 210, 230)
        alpha = SIDEBAR_ALPHA / 255
        for group in (QPalette.ColorGroup.Active, QPalette.ColorGroup.Inactive):
            text = palette.color(group, QPalette.ColorRole.WindowText)
            window_color = palette.color(group, QPalette.ColorRole.Window)
            # KFilePlacesViewDelegate::mixedColor(WindowText, Window, 60).
            title = tuple(
                (t * 60 + w * 40) // 100
                for t, w in zip(text.getRgb()[:3], window_color.getRgb()[:3])
            )
            # An opaque window shows its own plane behind the sidebar.
            plane = window.palette().color(group, QPalette.ColorRole.Window)
            behind = (
                ((0, 0, 0), (255, 255, 255))
                if self.see_through
                else (plane.getRgb()[:3],)
            )
            for desktop in behind:
                background = tuple(
                    alpha * s + (1 - alpha) * d for s, d in zip(sidebar, desktop)
                )
                self.assertGreaterEqual(
                    contrast_ratio(title, background), 4.5, (group, desktop)
                )


if __name__ == "__main__":
    unittest.main()
