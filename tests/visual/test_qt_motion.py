# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Reduced motion, from the portal or from Qt, stops the style's motion."""

from __future__ import annotations

import unittest

from private_portal import (
    main_on_private_bus,
    portal_connection,
    send_appearance,
    wait_until,
)
from PyQt6.QtCore import Qt
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import QProgressBar, QPushButton
from style_under_test import big_application

# Longer than the style's 200 ms hover fade.
HOVER_SETTLE_MS = 600
# A busy bar loops every 800 ms; 300 ms later it stands elsewhere.
BUSY_SAMPLE_MS = 300


def shown_busy_bar(test: unittest.TestCase) -> QProgressBar:
    bar = QProgressBar()
    bar.setRange(0, 0)
    bar.resize(200, 20)
    bar.show()
    test.assertTrue(QTest.qWaitForWindowExposed(bar))
    test.addCleanup(bar.close)
    return bar


def busy_bar_moves(bar: QProgressBar) -> bool:
    before = bar.grab().toImage()
    QTest.qWait(BUSY_SAMPLE_MS)
    return bar.grab().toImage() != before


def hover_fades(test: unittest.TestCase) -> bool:
    """Whether a button's first frame under the pointer differs from where it settles."""
    button = QPushButton("Hover")
    button.resize(120, 40)
    button.show()
    test.assertTrue(QTest.qWaitForWindowExposed(button))
    button.setAttribute(Qt.WidgetAttribute.WA_UnderMouse, True)
    first = button.grab().toImage()
    QTest.qWait(HOVER_SETTLE_MS)
    settled = button.grab().toImage()
    button.close()
    return first != settled


class ReducedMotionTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()

    def test_reduced_motion_stops_motion(self) -> None:
        bar = shown_busy_bar(self)
        portal = portal_connection(self, "motion-portal")

        def reduce(value: int) -> None:
            send_appearance(portal, "reduced-motion", value)

        def bar_moves() -> bool:
            return busy_bar_moves(bar)

        self.addCleanup(wait_until, bar_moves, lambda: reduce(0))
        # Repeated until the style has learned who owns the portal's name.
        self.assertTrue(wait_until(lambda: not bar_moves(), lambda: reduce(1)))
        self.assertFalse(hover_fades(self))

        self.assertTrue(wait_until(bar_moves, lambda: reduce(0)))
        self.assertTrue(hover_fades(self))


if __name__ == "__main__":
    main_on_private_bus()
