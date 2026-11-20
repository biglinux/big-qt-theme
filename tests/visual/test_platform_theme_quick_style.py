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

# Prints the style Qt Quick resolves, the one a child process inherits, and
# what the theme mapped. The second argument is a resource file the program
# registers before its application, as a compiled-in one is.
PROGRAM = """
import json, sys
from PyQt6.QtCore import QProcess, QResource
from PyQt6.QtGui import QGuiApplication
from PyQt6.QtWidgets import QApplication
if sys.argv[2] and not QResource.registerResource(sys.argv[2]):
    raise SystemExit(f"cannot register {sys.argv[2]}")
application = (QApplication if sys.argv[1] == "widgets" else QGuiApplication)([])
with open("/proc/self/maps", encoding="utf-8") as maps:
    mapped = {line.split("/")[-1].strip() for line in maps if "/" in line}
child = QProcess()
child.start(sys.executable, ["-I", "-c", "import os; print(os.environ.get('QT_QUICK_CONTROLS_STYLE', ''), end='')"])
if not child.waitForFinished(30000):
    raise SystemExit("the child process did not finish")
# Imported only now: the program maps Qt Quick here, the theme must not have.
from PyQt6.QtQuickControls2 import QQuickStyle
print(json.dumps({
    "style": QQuickStyle.name(),
    "child": bytes(child.readAllStandardOutput()).decode(),
    "theme": any(name.startswith("big-platform-theme") for name in mapped),
    "quick": sorted(n for n in mapped if n.startswith(("libQt6Quick", "libQt6Qml"))),
}))
"""


class QuickStyleTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        root = Path(os.environ["XDG_CONFIG_HOME"])
        # A QML import path with both of KDE's styles, and one with neither.
        cls.styles = root / "qml-with-styles"
        for module in ("org/kde/desktop", "org/kde/breeze"):
            (cls.styles / module).mkdir(parents=True)
            (cls.styles / module / "qmldir").write_text("", encoding="utf-8")
        cls.bare = root / "qml-bare"
        cls.bare.mkdir()
        # A program's own :/qtquickcontrols2.conf, compiled by Qt's rcc.
        own = root / "own-resource"
        own.mkdir()
        (own / "qtquickcontrols2.conf").write_text(
            "[Controls]\nStyle=Universal\n", encoding="utf-8"
        )
        (own / "own.qrc").write_text(
            '<RCC><qresource prefix="/">'
            "<file>qtquickcontrols2.conf</file>"
            "</qresource></RCC>\n",
            encoding="utf-8",
        )
        tools = Path(QLibraryInfo.path(QLibraryInfo.LibraryPath.LibraryExecutablesPath))
        cls.own_resource = own / "own.rcc"
        subprocess.run(
            [tools / "rcc", "--binary", "-o", cls.own_resource, own / "own.qrc"],
            check=True,
            timeout=60,
        )

    def quick_style(
        self, kind: str, imports: Path, preset: str | None, resource: Path | None
    ) -> tuple[str, str]:
        environment = os.environ.copy()
        environment["QML_IMPORT_PATH"] = str(imports)
        environment.pop("QT_QUICK_CONTROLS_STYLE", None)
        if preset:
            environment["QT_QUICK_CONTROLS_STYLE"] = preset
        completed = subprocess.run(
            [sys.executable, "-c", PROGRAM, kind, str(resource or "")],
            env=environment,
            check=True,
            timeout=60,
            stdout=subprocess.PIPE,
            encoding="utf-8",
        )
        report = json.loads(completed.stdout)
        self.assertTrue(report["theme"], "the big platform theme did not load")
        self.assertEqual(report["quick"], [], "naming the style mapped Qt Quick")
        return report["style"], report["child"]

    def test_style_follows_application_kind(self) -> None:
        # Qt refuses to load QML under a style that is not installed. Beside
        # QML_IMPORT_PATH it looks in its own QML directory, which this machine
        # may or may not have the styles in. With no style named, Qt Quick
        # takes its documented default for Linux, Fusion.
        qml = Path(QLibraryInfo.path(QLibraryInfo.LibraryPath.QmlImportsPath))
        installed = {
            style: style
            if (qml / style.replace(".", "/") / "qmldir").exists()
            else "Fusion"
            for style in ("org.kde.desktop", "org.kde.breeze")
        }
        own = self.own_resource
        # Expected: the style Qt Quick resolves, then the one a child inherits,
        # which only the person's environment names.
        cases = (
            ("widgets", self.styles, None, None, ("org.kde.desktop", "")),
            ("gui", self.styles, None, None, ("org.kde.breeze", "")),
            ("widgets", self.styles, "Material", None, ("Material", "Material")),
            ("widgets", self.styles, None, own, ("Universal", "")),
            ("gui", self.styles, "Material", own, ("Material", "Material")),
            ("widgets", self.bare, None, None, (installed["org.kde.desktop"], "")),
            ("gui", self.bare, None, None, (installed["org.kde.breeze"], "")),
        )
        for kind, imports, preset, resource, expected in cases:
            with self.subTest(
                kind=kind, imports=imports.name, preset=preset, own=bool(resource)
            ):
                self.assertEqual(
                    self.quick_style(kind, imports, preset, resource), expected
                )


if __name__ == "__main__":
    unittest.main()
