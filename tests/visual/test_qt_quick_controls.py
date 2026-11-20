# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""A QML program gets the style's busy bar motion and window drag through the Qt Quick helper."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

# The offscreen platform has no OpenGL.
os.environ["QT_QUICK_BACKEND"] = "software"

from PyQt6.QtCore import QByteArray, Qt
from PyQt6.QtQml import QQmlApplicationEngine
from PyQt6.QtQuick import QQuickWindow
from PyQt6.QtQuickControls2 import QQuickStyle
from PyQt6.QtTest import QTest
from style_under_test import big_application

# A busy bar loops every 800 ms; 300 ms later it stands elsewhere.
BUSY_SAMPLE_MS = 300

BUSY_WINDOW = b"""
import QtQuick
import QtQuick.Controls
ApplicationWindow {
    width: 220
    height: 60
    visible: true
    ProgressBar {
        anchors.centerIn: parent
        width: 200
        indeterminate: true
    }
}
"""


def mapped_paths() -> set[Path]:
    with open("/proc/self/maps", encoding="utf-8") as maps:
        return {Path(line.split()[5]) for line in maps if len(line.split()) == 6}


def shown_busy_window(engine: QQmlApplicationEngine) -> QQuickWindow:
    """Show a QML window with an indeterminate progress bar drawn by the application's style."""
    # qqc2-desktop-style draws its controls with the application's QStyle.
    # Set here, it wins over QT_STYLE_OVERRIDE, which Qt Quick Controls also reads.
    QQuickStyle.setStyle("org.kde.desktop")
    engine.loadData(QByteArray(BUSY_WINDOW))
    roots = engine.rootObjects()
    if not roots or not isinstance(roots[0], QQuickWindow):
        raise AssertionError("the QML busy window did not load")
    if not QTest.qWaitForWindowExposed(roots[0]):
        raise AssertionError("the QML busy window was never exposed")
    return roots[0]


class QuickControlsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.engine = QQmlApplicationEngine()
        cls.window = shown_busy_window(cls.engine)

    def test_helper_loaded_from_build(self) -> None:
        helper_directory = Path(os.environ["STYLE_PLUGIN_ROOT"], "big-qt-theme")
        helpers = {path for path in mapped_paths() if path.parent == helper_directory}
        self.assertTrue(helpers, f"no Qt Quick helper mapped from {helper_directory}")

    def test_busy_bar_moves(self) -> None:
        before = self.window.grabWindow()
        QTest.qWait(BUSY_SAMPLE_MS)
        self.assertNotEqual(self.window.grabWindow(), before)

    def test_content_item_takes_drag_presses(self) -> None:
        # The style's window drag listens to presses that reach the content item.
        self.assertEqual(
            self.window.contentItem().acceptedMouseButtons(),
            Qt.MouseButton.LeftButton,
        )


if __name__ == "__main__":
    unittest.main()
