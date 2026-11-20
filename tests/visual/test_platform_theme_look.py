# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""A program under the `big` platform theme takes its look from kdeglobals."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

from PyQt6.QtCore import QCoreApplication, Qt
from PyQt6.QtGui import QColor, QFont, QFontDatabase, QIcon, QPalette
from PyQt6.QtWidgets import QApplication, QStyle
from theme_under_test import theme_application, write_kdeglobals

KDEGLOBALS = {
    "Colors:Window": {
        "BackgroundNormal": "30,40,50",
        "ForegroundNormal": "250,240,230",
    },
    "Colors:View": {
        "BackgroundNormal": "10,20,30",
        "BackgroundAlternate": "15,25,35",
        "ForegroundNormal": "200,210,220",
        "ForegroundInactive": "7,8,9",
        "ForegroundLink": "1,2,3",
        "ForegroundVisited": "4,5,6",
    },
    "Colors:Button": {
        "BackgroundNormal": "60,70,80",
        "ForegroundNormal": "90,100,110",
    },
    "Colors:Selection": {
        "BackgroundNormal": "120,130,140",
        "ForegroundNormal": "150,160,170",
    },
    "Colors:Tooltip": {
        "BackgroundNormal": "180,190,200",
        "ForegroundNormal": "210,220,230",
    },
    # Descriptions as Qt 6 writes them: 16 fields, then the style name.
    "General": {
        "font": "DejaVu Sans,13,-1,5,700,0,0,0,0,0,0,0,0,0,0,1,Bold",
        "fixed": "DejaVu Sans Mono,9,-1,5,400,0,0,0,0,0,0,0,0,0,0,1",
        "menuFont": "DejaVu Serif,12,-1,5,400,0,0,0,0,0,0,0,0,0,0,1",
        "toolBarFont": "DejaVu Serif,11,-1,5,400,0,0,0,0,0,0,0,0,0,0,1",
        "smallestReadableFont": "DejaVu Sans,7,-1,5,400,0,0,0,0,0,0,0,0,0,0,1",
    },
    "KDE": {
        "widgetStyle": "Windows",
        "DoubleClickInterval": "345",
        "SingleClick": "true",
        "ShowIconsInMenuItems": "false",
    },
    "Toolbar style": {"ToolButtonStyle": "TextUnderIcon"},
    "Icons": {"Theme": "TestIcons"},
}

# The colour of the scheme each palette role takes, as the documentation of
# KColorScheme::createApplicationPalette lists them.
PALETTE_ROLES = (
    (QPalette.ColorRole.Window, "Colors:Window", "BackgroundNormal"),
    (QPalette.ColorRole.WindowText, "Colors:Window", "ForegroundNormal"),
    (QPalette.ColorRole.Base, "Colors:View", "BackgroundNormal"),
    (QPalette.ColorRole.AlternateBase, "Colors:View", "BackgroundAlternate"),
    (QPalette.ColorRole.Text, "Colors:View", "ForegroundNormal"),
    (QPalette.ColorRole.PlaceholderText, "Colors:View", "ForegroundInactive"),
    (QPalette.ColorRole.Link, "Colors:View", "ForegroundLink"),
    (QPalette.ColorRole.LinkVisited, "Colors:View", "ForegroundVisited"),
    (QPalette.ColorRole.Button, "Colors:Button", "BackgroundNormal"),
    (QPalette.ColorRole.ButtonText, "Colors:Button", "ForegroundNormal"),
    (QPalette.ColorRole.Highlight, "Colors:Selection", "BackgroundNormal"),
    (QPalette.ColorRole.HighlightedText, "Colors:Selection", "ForegroundNormal"),
    (QPalette.ColorRole.ToolTipBase, "Colors:Tooltip", "BackgroundNormal"),
    (QPalette.ColorRole.ToolTipText, "Colors:Tooltip", "ForegroundNormal"),
)

SYMBOLIC_ICON = """<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16">
<style type="text/css" id="current-color-scheme">.ColorScheme-Text { color:#232629; }</style>
<rect class="ColorScheme-Text" fill="currentColor" width="16" height="16"/>
</svg>
"""

ICON_THEME_INDEX = """[Icon Theme]
Name=TestIcons
Comment=One symbolic icon
Inherits=hicolor
Directories=scalable/actions
FollowsColorScheme=true

[scalable/actions]
Size=16
MinSize=8
MaxSize=256
Type=Scalable
Context=Actions
"""


def scheme_colour(group: str, key: str) -> QColor:
    return QColor(*(int(part) for part in KDEGLOBALS[group][key].split(",")))


def write_icon_theme() -> None:
    theme = Path(os.environ["XDG_DATA_HOME"], "icons", "TestIcons")
    actions = theme / "scalable" / "actions"
    actions.mkdir(parents=True)
    (theme / "index.theme").write_text(ICON_THEME_INDEX, encoding="utf-8")
    (actions / "probe-symbolic.svg").write_text(SYMBOLIC_ICON, encoding="utf-8")


class LookTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        write_kdeglobals(KDEGLOBALS)
        write_icon_theme()
        cls.application = theme_application()

    def test_palette_follows_colour_scheme(self) -> None:
        palette = QApplication.palette()
        for role, group, key in PALETTE_ROLES:
            with self.subTest(role=role.name):
                self.assertEqual(
                    palette.color(QPalette.ColorGroup.Active, role).name(),
                    scheme_colour(group, key).name(),
                )

    def test_dark_window_reports_dark(self) -> None:
        self.assertEqual(QApplication.styleHints().colorScheme(), Qt.ColorScheme.Dark)

    def test_fonts_follow_kdeglobals(self) -> None:
        system = QFontDatabase.SystemFont
        fonts = {
            "default": QFont(),
            "application": QApplication.font(),
            "fixed": QFontDatabase.systemFont(system.FixedFont),
            "menu": QApplication.font("QMenu"),
            "tool button": QApplication.font("QToolButton"),
            "smallest": QFontDatabase.systemFont(system.SmallestReadableFont),
        }
        described = {
            name: (font.family(), font.pointSize(), font.bold())
            for name, font in fonts.items()
        }
        self.assertEqual(
            described,
            {
                "default": ("DejaVu Sans", 13, True),
                "application": ("DejaVu Sans", 13, True),
                "fixed": ("DejaVu Sans Mono", 9, False),
                "menu": ("DejaVu Serif", 12, False),
                "tool button": ("DejaVu Serif", 11, False),
                "smallest": ("DejaVu Sans", 7, False),
            },
        )

    def test_widget_style_follows_kdeglobals(self) -> None:
        self.assertEqual(QApplication.style().objectName().lower(), "windows")

    def test_hints_follow_kdeglobals(self) -> None:
        style = QApplication.style()
        hint = QStyle.StyleHint
        attribute = Qt.ApplicationAttribute.AA_DontShowIconsInMenus
        self.assertEqual(
            {
                "double click": QApplication.styleHints().mouseDoubleClickInterval(),
                "single click": style.styleHint(
                    hint.SH_ItemView_ActivateItemOnSingleClick
                ),
                "tool button": style.styleHint(hint.SH_ToolButtonStyle),
                "menu icons hidden": QCoreApplication.testAttribute(attribute),
                "icon theme": QIcon.themeName(),
            },
            {
                "double click": 345,
                "single click": 1,
                "tool button": Qt.ToolButtonStyle.ToolButtonTextUnderIcon.value,
                "menu icons hidden": True,
                "icon theme": "TestIcons",
            },
        )

    def test_symbolic_icon_takes_text_colour(self) -> None:
        image = QIcon.fromTheme("probe-symbolic").pixmap(32, 32).toImage()
        self.assertFalse(image.isNull(), "the icon theme gave no icon")
        self.assertEqual(
            image.pixelColor(16, 16).name(),
            scheme_colour("Colors:Window", "ForegroundNormal").name(),
        )


if __name__ == "__main__":
    unittest.main()
