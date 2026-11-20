# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""The Qt Quick Controls style the `big` theme names for a program.

The theme names it once, while the application is built, so each case is a
program of its own.
"""

from __future__ import annotations

import json
import os
import subprocess
import sys
import unittest
from pathlib import Path

from PyQt6.QtCore import QLibraryInfo

# Prints the style variable as the process itself reads it, and what it mapped.
PROGRAM = """
import json, sys
from PyQt6.QtCore import QProcessEnvironment
from PyQt6.QtGui import QGuiApplication
from PyQt6.QtWidgets import QApplication
application = (QApplication if sys.argv[1] == "widgets" else QGuiApplication)([])
with open("/proc/self/maps", encoding="utf-8") as maps:
    mapped = {line.split("/")[-1].strip() for line in maps if "/" in line}
print(json.dumps({
    "style": QProcessEnvironment.systemEnvironment().value("QT_QUICK_CONTROLS_STYLE"),
    "theme": any(name.startswith("big-platform-theme") for name in mapped),
    "quick": sorted(n for n in mapped if n.startswith(("libQt6Quick", "libQt6Qml"))),
}))
"""


class QuickStyleTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        # A QML import path with both of KDE's styles, and one with neither.
        cls.styles = Path(os.environ["XDG_CONFIG_HOME"], "qml-with-styles")
        for module in ("org/kde/desktop", "org/kde/breeze"):
            (cls.styles / module).mkdir(parents=True)
            (cls.styles / module / "qmldir").write_text("", encoding="utf-8")
        cls.bare = Path(os.environ["XDG_CONFIG_HOME"], "qml-bare")
        cls.bare.mkdir()

    def named_style(self, kind: str, imports: Path, preset: str | None = None) -> str:
        environment = os.environ.copy()
        environment["QML_IMPORT_PATH"] = str(imports)
        environment.pop("QT_QUICK_CONTROLS_STYLE", None)
        if preset:
            environment["QT_QUICK_CONTROLS_STYLE"] = preset
        completed = subprocess.run(
            [sys.executable, "-c", PROGRAM, kind],
            env=environment,
            check=True,
            timeout=60,
            stdout=subprocess.PIPE,
            encoding="utf-8",
        )
        report = json.loads(completed.stdout)
        self.assertTrue(report["theme"], "the big platform theme did not load")
        self.assertEqual(report["quick"], [], "naming the style mapped Qt Quick")
        return report["style"]

    def test_style_follows_application_kind(self) -> None:
        # Qt refuses to load QML under a style that is not installed. Beside
        # QML_IMPORT_PATH it looks in its own QML directory, which this machine
        # may or may not have the styles in.
        qml = Path(QLibraryInfo.path(QLibraryInfo.LibraryPath.QmlImportsPath))
        installed = {
            style: style if (qml / style.replace(".", "/") / "qmldir").exists() else ""
            for style in ("org.kde.desktop", "org.kde.breeze")
        }
        cases = (
            ("widgets", self.styles, None, "org.kde.desktop"),
            ("gui", self.styles, None, "org.kde.breeze"),
            ("widgets", self.styles, "Material", "Material"),
            ("widgets", self.bare, None, installed["org.kde.desktop"]),
            ("gui", self.bare, None, installed["org.kde.breeze"]),
        )
        for kind, imports, preset, expected in cases:
            with self.subTest(kind=kind, imports=imports.name, preset=preset):
                self.assertEqual(self.named_style(kind, imports, preset), expected)


if __name__ == "__main__":
    unittest.main()
