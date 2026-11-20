# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""A session bus of the suite's own, where the suite speaks for the settings portal."""

from __future__ import annotations

import os
import sys
import time
import unittest
from collections.abc import Callable
from pathlib import Path

from PyQt6.QtCore import QVariant
from PyQt6.QtDBus import QDBusConnection, QDBusMessage, QDBusVariant
from PyQt6.QtTest import QTest

PORTAL_SERVICE = "org.freedesktop.portal.Desktop"
PRIVATE_BUS_MARKER = "BIG_QT_THEME_PRIVATE_BUS"


def wait_until(condition: Callable[[], bool], step: Callable[[], None]) -> bool:
    deadline = time.monotonic() + 5
    while not condition():
        if time.monotonic() > deadline:
            return False
        step()
        QTest.qWait(50)
    return True


def portal_connection(test: unittest.TestCase, name: str) -> QDBusConnection:
    """A connection of its own that owns the portal's name until the test ends."""
    connection = QDBusConnection.connectToBus(QDBusConnection.BusType.SessionBus, name)
    test.addCleanup(QDBusConnection.disconnectFromBus, name)
    test.assertTrue(connection.registerService(PORTAL_SERVICE))
    return connection


def send_appearance(connection: QDBusConnection, key: str, value: int) -> None:
    """Announce a change of an org.freedesktop.appearance setting."""
    signal = QDBusMessage.createSignal(
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.Settings",
        "SettingChanged",
    )
    signal.setArguments(
        ["org.freedesktop.appearance", key, QDBusVariant(QVariant(value))]
    )
    connection.send(signal)


def bus_round_trip(connection: QDBusConnection) -> None:
    """Return once the bus has handled what the connection sent before."""
    connection.interface().isServiceRegistered(PORTAL_SERVICE)


def main_on_private_bus() -> None:
    """Run the suite's tests on a bus nothing else is on and which activates nothing."""
    if os.environ.get(PRIVATE_BUS_MARKER) != "1":
        sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
        from run_style_contract_test import PRIVATE_BUS_CONFIG

        config_home = Path(os.environ["XDG_CONFIG_HOME"])
        config = config_home / "session-bus.conf"
        config.write_text(
            PRIVATE_BUS_CONFIG.format(directory=config_home), encoding="utf-8"
        )
        os.environ[PRIVATE_BUS_MARKER] = "1"
        os.execvp(
            "dbus-run-session",
            [
                "dbus-run-session",
                f"--config-file={config}",
                "--",
                sys.executable,
                *sys.argv,
            ],
        )
    unittest.main()
