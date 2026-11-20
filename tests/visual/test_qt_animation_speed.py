# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""An animation speed of zero (AnimationDurationFactor) stops the style's motion."""

from __future__ import annotations

import os
import unittest

from style_under_test import big_application
from test_qt_motion import busy_bar_moves, hover_fades, shown_busy_bar


class AnimationSpeedTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()

    def test_speed_sets_motion(self) -> None:
        moving = float(os.environ["EXPECTED_ANIMATION_DURATION_FACTOR"]) > 0
        self.assertEqual(busy_bar_moves(shown_busy_bar(self)), moving)
        self.assertEqual(hover_fades(self), moving)


if __name__ == "__main__":
    unittest.main()
