# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""A widget program under the style never loads Qt Quick."""

from __future__ import annotations

import unittest
from pathlib import Path

from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import QProgressBar, QPushButton, QVBoxLayout, QWidget
from style_under_test import big_application


def mapped_names() -> set[str]:
    with open("/proc/self/maps", encoding="utf-8") as maps:
        return {Path(line.split()[5]).name for line in maps if len(line.split()) == 6}


class QuickIsolationTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()

    def test_widget_window_skips_quick(self) -> None:
        window = QWidget()
        layout = QVBoxLayout(window)
        layout.addWidget(QPushButton("Button"))
        bar = QProgressBar()
        bar.setRange(0, 0)
        layout.addWidget(bar)
        window.show()
        self.assertTrue(QTest.qWaitForWindowExposed(window))
        window.grab()
        quick = sorted(
            name
            for name in mapped_names()
            if name.startswith(("libQt6Quick", "libQt6Qml"))
        )
        self.assertEqual(quick, [], "a widget program mapped Qt Quick")


if __name__ == "__main__":
    unittest.main()
