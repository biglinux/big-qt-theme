# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""The color measures the suites assert on, for a QColor or red, green, blue in 0-255."""

from __future__ import annotations

import math

from PyQt6.QtGui import QColor, QImage

Color = QColor | tuple[float, float, float]


def _channels(color: Color) -> tuple[float, float, float]:
    """Red, green and blue on the 0-255 scale, a QColor at its full 16-bit precision."""
    if isinstance(color, QColor):
        rgb = color.rgba64()
        return rgb.red() / 257, rgb.green() / 257, rgb.blue() / 257
    return color


def pixel(image: QImage, x: int, y: int) -> tuple[int, int, int]:
    color = image.pixelColor(x, y)
    return color.red(), color.green(), color.blue()


def lightness(color: Color) -> float:
    red, green, blue = _channels(color)
    return 0.2126 * red + 0.7152 * green + 0.0722 * blue


def color_distance(left: Color, right: Color) -> float:
    return math.dist(_channels(left), _channels(right))


def contrast_ratio(first: Color, second: Color) -> float:
    """WCAG 2 contrast ratio."""

    def luminance(color: Color) -> float:
        linear = [
            value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4
            for value in (channel / 255 for channel in _channels(color))
        ]
        return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]

    low, high = sorted((luminance(first), luminance(second)))
    return (high + 0.05) / (low + 0.05)
