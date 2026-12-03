# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Which platform theme Qt builds for each desktop name.

Qt derives theme names from XDG_CURRENT_DESKTOP only on Wayland and X11; its
offscreen platform offers its own theme alone. So the probe runs on a headless
Weston of the suite's own, in a runtime directory no desktop uses.
"""

from __future__ import annotations

import json
import os
import subprocess
import time
import unittest
from pathlib import Path

from PyQt6.QtCore import QLibraryInfo

SOCKET = "big-qt-theme-test"
BIG_THEME = "Big::PlatformTheme"
PLASMA_PLUGIN = "KDEPlasmaPlatformTheme6.so"
TOOLKITS_A_WIDGET_PROGRAM_SKIPS = ("libQt6Quick", "libQt6Qml", "libgtk-", "libgdk-")


class SelectionTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.runtime = Path(os.environ["XDG_CONFIG_HOME"], "runtime")
        cls.runtime.mkdir(mode=0o700)
        environment = os.environ.copy()
        for inherited in ("WAYLAND_DISPLAY", "DISPLAY"):
            environment.pop(inherited, None)
        environment["XDG_RUNTIME_DIR"] = str(cls.runtime)
        compositor = subprocess.Popen(
            ["weston", "--backend=headless", f"--socket={SOCKET}", "--idle-time=0"],
            env=environment,
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        )

        def stop() -> None:
            compositor.terminate()
            compositor.wait(timeout=10)

        cls.addClassCleanup(stop)
        deadline = time.monotonic() + 10
        while not (cls.runtime / SOCKET).exists():
            if compositor.poll() is not None or time.monotonic() > deadline:
                raise AssertionError("the headless Weston did not open its socket")
            time.sleep(0.05)

    def probe(self, desktop: str, theme_variable: str | None) -> dict:
        """Run a widget program on `desktop` and return what it reports."""
        environment = os.environ.copy()
        for inherited in (
            "DISPLAY",
            "KDE_SESSION_VERSION",
            "QT_QPA_PLATFORMTHEME",
            "QT_STYLE_OVERRIDE",
        ):
            environment.pop(inherited, None)
        environment.update(
            {
                "QT_QPA_PLATFORM": "wayland",
                "WAYLAND_DISPLAY": SOCKET,
                "XDG_RUNTIME_DIR": str(self.runtime),
                "XDG_CURRENT_DESKTOP": desktop,
            }
        )
        if desktop == "KDE":
            # Plasma sets it, and Qt picks its own KDE theme only when it is set.
            environment["KDE_SESSION_VERSION"] = "6"
        if theme_variable:
            environment["QT_QPA_PLATFORMTHEME"] = theme_variable
        completed = subprocess.run(
            [str(Path(os.environ["STYLE_PLUGIN_ROOT"], "platform-theme-probe"))],
            env=environment,
            check=True,
            timeout=60,
            stdout=subprocess.PIPE,
            encoding="utf-8",
        )
        return json.loads(completed.stdout)

    def assert_widget_program_stays_light(self, report: dict) -> None:
        heavy = [
            name
            for name in report["libraries"]
            if name.startswith(TOOLKITS_A_WIDGET_PROGRAM_SKIPS)
        ]
        self.assertEqual(heavy, [], "a widget program mapped Qt Quick or GTK")

    def test_big_desktops_select_big(self) -> None:
        for desktop in ("big-compositor:big", "big:KDE"):
            with self.subTest(desktop=desktop):
                report = self.probe(desktop, None)
                self.assertEqual(report["theme"], BIG_THEME)
                self.assert_widget_program_stays_light(report)

    def test_gnome_variable_selects_big(self) -> None:
        report = self.probe("GNOME", "big")
        self.assertEqual(report["theme"], BIG_THEME)
        self.assert_widget_program_stays_light(report)

    def test_plasma_keeps_kde_theme(self) -> None:
        report = self.probe("KDE", "big")
        # Plasma's plugin where it is installed, else the KDE theme inside Qt.
        self.assertIn("Kde", report["theme"])
        plugins = Path(QLibraryInfo.path(QLibraryInfo.LibraryPath.PluginsPath))
        if (plugins / "platformthemes" / PLASMA_PLUGIN).exists():
            self.assertIn(PLASMA_PLUGIN, report["libraries"])


if __name__ == "__main__":
    unittest.main()
