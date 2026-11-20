# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""What the style's keys change."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

from PyQt6.QtCore import QMetaObject, QRect, Qt
from PyQt6.QtGui import QColor, QImage, QPainter
from PyQt6.QtWidgets import (
    QApplication,
    QStyle,
    QStyleOptionSlider,
)
from style_under_test import big_application

CONFIG_HOME = Path(os.environ["XDG_CONFIG_HOME"])
STYLE_CONFIG = CONFIG_HOME / "big-qt-themerc"


def reload_style_settings(
    application: QApplication, stock: str, settings: str = ""
) -> None:
    """Load the stock settings with these [Style] keys added."""
    STYLE_CONFIG.write_text(
        stock.replace("[Style]\n", f"[Style]\n{settings}", 1), encoding="utf-8"
    )
    QMetaObject.invokeMethod(application.style(), "configurationChanged")
    application.processEvents()


def scroll_bar_handle_width(style: QStyle, *, hovered: bool) -> int:
    extent = style.pixelMetric(QStyle.PixelMetric.PM_ScrollBarExtent)
    option = QStyleOptionSlider()
    option.rect = QRect(0, 0, extent, 100)
    option.orientation = Qt.Orientation.Vertical
    option.state = QStyle.StateFlag.State_Enabled
    if hovered:
        option.state |= QStyle.StateFlag.State_MouseOver
    image = QImage(option.rect.size(), QImage.Format.Format_ARGB32_Premultiplied)
    image.fill(QColor(0, 0, 0, 0))
    painter = QPainter(image)
    style.drawControl(QStyle.ControlElement.CE_ScrollBarSlider, option, painter, None)
    painter.end()
    return sum(1 for x in range(extent) if image.pixelColor(x, 50).alpha() > 0)


class StyleKeysTest(unittest.TestCase):
    """Settings keys reach what they name."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.stock_settings = STYLE_CONFIG.read_text(encoding="utf-8")
        cls.application = big_application()

    def test_scroll_bar_handle_reads_keys(self) -> None:
        style = self.application.style()
        self.addCleanup(reload_style_settings, self.application, self.stock_settings)
        # Defaults keep an 8 px handle, 3 px at rest and a 19 px extent;
        # otherwise the thickness, its percentage at rest, and the thickness
        # plus padding on each side and the separator's pixel.
        cases = {
            "": (19, 8, 3),
            (
                "ScrollBarSliderThicknessMouseOver=12\n"
                "ScrollBarSliderThicknessMouseNotOverPercent=50\n"
                "ScrollBarSliderPadding=2\n"
            ): (17, 12, 6),
        }
        for settings, expected in cases.items():
            with self.subTest(settings=settings):
                reload_style_settings(self.application, self.stock_settings, settings)
                measured = (
                    style.pixelMetric(QStyle.PixelMetric.PM_ScrollBarExtent),
                    scroll_bar_handle_width(style, hovered=True),
                    scroll_bar_handle_width(style, hovered=False),
                )
                self.assertEqual(measured, expected)


if __name__ == "__main__":
    unittest.main()
