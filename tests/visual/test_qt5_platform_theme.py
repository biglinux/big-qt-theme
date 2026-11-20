# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""A Qt 5 program under the `big` platform theme takes its look from kdeglobals."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

from PyQt5.QtGui import QFont, QFontDatabase, QPalette
from PyQt5.QtWidgets import QApplication

# Plasma 6 writes fonts as Qt 6 describes them: 16 fields, then the style name,
# the weight on the OpenType scale. Qt 5 writes 10 fields with its own weights.
KDEGLOBALS = """[Colors:Window]
BackgroundNormal=30,40,50
[Colors:Selection]
BackgroundNormal=120,130,140
[General]
font=DejaVu Sans,13,-1,5,700,0,0,0,0,0,0,0,0,0,0,1,Bold
fixed=DejaVu Sans Mono,9,-1,5,400,0,0,0,0,0,0,0,0,0,0,1
smallestReadableFont=DejaVu Sans,7,-1,5,500,0,0,0,0,0,0,0,0,0,0,1,Medium
menuFont=DejaVu Serif,12,-1,5,75,0,0,0,0,0
toolBarFont=not,a,font
[KDE]
widgetStyle=Windows
"""


def described(font: QFont) -> tuple[str, int, int, str]:
    return font.family(), font.pointSize(), font.weight(), font.styleName()


class Qt5PlatformThemeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        Path(os.environ["XDG_CONFIG_HOME"], "kdeglobals").write_text(
            KDEGLOBALS, encoding="utf-8"
        )
        cls.application = QApplication.instance() or QApplication([])
        themes = Path(os.environ["STYLE_PLUGIN_ROOT"], "platformthemes")
        with open("/proc/self/maps", encoding="utf-8") as maps:
            mapped = {Path(line.split()[5]) for line in maps if len(line.split()) == 6}
        if not any(path.parent == themes for path in mapped):
            raise AssertionError(f"the big platform theme did not load from {themes}")

    def test_fonts_follow_kdeglobals(self) -> None:
        fonts = {
            "default": QFont(),
            "fixed": QFontDatabase.systemFont(QFontDatabase.FixedFont),
            "smallest": QFontDatabase.systemFont(QFontDatabase.SmallestReadableFont),
            "legacy description": QApplication.font("QMenu"),
            "invalid description": QApplication.font("QToolButton"),
        }
        self.assertEqual(
            {name: described(font) for name, font in fonts.items()},
            {
                "default": ("DejaVu Sans", 13, QFont.Bold, "Bold"),
                "fixed": ("DejaVu Sans Mono", 9, QFont.Normal, ""),
                "smallest": ("DejaVu Sans", 7, QFont.Medium, "Medium"),
                "legacy description": ("DejaVu Serif", 12, QFont.Bold, ""),
                # Refused by Qt, which leaves the theme's fallback.
                "invalid description": ("Noto Sans", 10, QFont.Normal, ""),
            },
        )

    def test_palette_follows_colour_scheme(self) -> None:
        palette = QApplication.palette()
        self.assertEqual(
            (
                palette.color(QPalette.Active, QPalette.Window).name(),
                palette.color(QPalette.Active, QPalette.Highlight).name(),
            ),
            ("#1e2832", "#78828c"),
        )

    def test_widget_style_follows_kdeglobals(self) -> None:
        self.assertEqual(QApplication.style().objectName().lower(), "windows")


if __name__ == "__main__":
    unittest.main()
