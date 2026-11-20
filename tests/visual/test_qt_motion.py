# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""What stops the style's motion: reduced motion and an animation speed of zero."""

from __future__ import annotations

import os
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


class MotionTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.duration_factor = float(os.environ["EXPECTED_ANIMATION_DURATION_FACTOR"])

    def setUp(self) -> None:
        self.bar = QProgressBar()
        self.bar.setRange(0, 0)
        self.bar.resize(200, 20)
        self.bar.show()
        self.assertTrue(QTest.qWaitForWindowExposed(self.bar))
        self.addCleanup(self.bar.close)

    def busy_bar_moves(self) -> bool:
        before = self.bar.grab().toImage()
        QTest.qWait(BUSY_SAMPLE_MS)
        return self.bar.grab().toImage() != before

    def hover_fades(self) -> bool:
        """Whether a button's first frame under the pointer differs from where it settles."""
        button = QPushButton("Hover")
        button.resize(120, 40)
        button.show()
        self.assertTrue(QTest.qWaitForWindowExposed(button))
        button.setAttribute(Qt.WidgetAttribute.WA_UnderMouse, True)
        first = button.grab().toImage()
        QTest.qWait(HOVER_SETTLE_MS)
        settled = button.grab().toImage()
        button.close()
        return first != settled

    def test_duration_factor_sets_motion(self) -> None:
        moving = self.duration_factor > 0
        self.assertEqual(self.busy_bar_moves(), moving)
        self.assertEqual(self.hover_fades(), moving)

    def test_reduced_motion_stops_motion(self) -> None:
        if self.duration_factor == 0:
            self.skipTest("an animation speed of zero keeps motion off throughout")
        portal = portal_connection(self, "motion-portal")

        def reduce(value: int) -> None:
            send_appearance(portal, "reduced-motion", value)

        self.addCleanup(wait_until, self.busy_bar_moves, lambda: reduce(0))
        # Repeated until the style has learned who owns the portal's name.
        self.assertTrue(
            wait_until(lambda: not self.busy_bar_moves(), lambda: reduce(1))
        )
        self.assertFalse(self.hover_fades())

        self.assertTrue(wait_until(self.busy_bar_moves, lambda: reduce(0)))
        self.assertTrue(self.hover_fades())


if __name__ == "__main__":
    main_on_private_bus()
