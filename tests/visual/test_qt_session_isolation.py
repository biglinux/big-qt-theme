# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""The style under test never reaches the desktop's session bus."""

from __future__ import annotations

import unittest

from PyQt6.QtDBus import QDBusConnection
from style_under_test import big_application


class SessionIsolationTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()

    def test_desktop_bus_unreachable(self) -> None:
        # The desktop's portal would hand the style its contrast and icons.
        self.assertFalse(QDBusConnection.sessionBus().isConnected())


if __name__ == "__main__":
    unittest.main()
