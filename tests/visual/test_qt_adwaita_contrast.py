# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""What the settings portal's high contrast changes: the caret and the edges."""

from __future__ import annotations

import os
import unittest

from color_metrics import contrast_ratio
from private_portal import wait_until
from PyQt6.QtCore import QRect, Qt
from PyQt6.QtGui import QColor, QImage, QPainter, QPalette
from PyQt6.QtWidgets import (
    QCheckBox,
    QLineEdit,
    QPushButton,
    QRadioButton,
    QStyle,
    QStyleFactory,
    QStyleOptionButton,
    QWidget,
)
from style_under_test import big_application

WINDOW = QColor(240, 240, 240)
BASE = QColor(255, 255, 255)
TEXT = QColor(0, 0, 0)
# HighContrastEdgeAlpha's default: edges take half the text colour.
EDGE = QColor(120, 120, 120)


class ContrastTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.high_contrast = os.environ["EXPECTED_HIGH_CONTRAST"] == "1"
        cls.stock_caret = QStyleFactory.create("Fusion").pixelMetric(
            QStyle.PixelMetric.PM_TextCursorWidth
        )
        if cls.high_contrast:
            # The style asks the portal without waiting; give the answer time.
            wait_until(lambda: cls.caret_width() != cls.stock_caret, lambda: None)

    @classmethod
    def caret_width(cls) -> int:
        return cls.application.style().pixelMetric(
            QStyle.PixelMetric.PM_TextCursorWidth
        )

    def render_left_edge(self, control: QWidget) -> QColor:
        """The first pixel off the window surface along the control's middle row."""
        palette = QPalette(self.application.palette())
        for role, color in (
            (QPalette.ColorRole.Window, WINDOW),
            (QPalette.ColorRole.Base, QColor(255, 255, 255)),
            (QPalette.ColorRole.Button, QColor(224, 224, 224)),
            (QPalette.ColorRole.Text, TEXT),
            (QPalette.ColorRole.WindowText, TEXT),
            (QPalette.ColorRole.ButtonText, TEXT),
        ):
            palette.setColor(role, color)
        window = QWidget()
        window.setPalette(palette)
        window.setAutoFillBackground(True)
        window.resize(160, 60)
        control.setParent(window)
        control.setGeometry(10, 10, 120, 34)
        image = QImage(window.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(Qt.GlobalColor.transparent)
        window.render(image)

        for x in range(10, 30):
            pixel = image.pixelColor(x, 27)
            if pixel != WINDOW:
                return pixel
        self.fail(f"{type(control).__name__} painted nothing at its left edge")

    def render_ring(
        self,
        control: QWidget,
        *,
        hovered: bool,
        window: QColor = WINDOW,
        base: QColor = BASE,
        text: QColor = TEXT,
    ) -> QColor:
        """The strongest pixel of an unchecked mark's left edge, on its middle row."""
        control.setProperty("_kde_no_animations", True)
        primitive = (
            QStyle.PrimitiveElement.PE_IndicatorCheckBox
            if isinstance(control, QCheckBox)
            else QStyle.PrimitiveElement.PE_IndicatorRadioButton
        )
        option = QStyleOptionButton()
        option.initFrom(control)
        option.rect = QRect(2, 2, 20, 20)
        option.palette.setColor(QPalette.ColorRole.Window, window)
        option.palette.setColor(QPalette.ColorRole.Base, base)
        option.palette.setColor(QPalette.ColorRole.WindowText, text)
        option.state = QStyle.StateFlag.State_Enabled | QStyle.StateFlag.State_Off
        if hovered:
            option.state |= QStyle.StateFlag.State_MouseOver
        image = QImage(24, 24, QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(window)
        painter = QPainter(image)
        control.style().drawPrimitive(primitive, option, painter, control)
        painter.end()
        return max(
            (image.pixelColor(x, 12) for x in range(2, 8)),
            key=lambda pixel: contrast_ratio(pixel, window),
        )

    def test_unchecked_mark_ring_meets_non_text_contrast(self) -> None:
        # WCAG 1.4.11: the edge is all that shows an unchecked box, so it needs 3:1.
        schemes = {
            "light": (QColor("#f4f7fc"), QColor("#ffffff"), QColor("#202733")),
            "dark": (QColor("#282e3a"), QColor("#1e2430"), QColor("#e3e8f0")),
        }
        for scheme, (window, base, text) in schemes.items():
            for control in (QCheckBox(), QRadioButton()):
                with self.subTest(scheme=scheme, control=type(control).__name__):
                    ring = self.render_ring(
                        control, hovered=False, window=window, base=base, text=text
                    )
                    self.assertGreaterEqual(
                        contrast_ratio(ring, window), 3.0, ring.name()
                    )

    def test_hovered_mark_ring_keeps_its_weight(self) -> None:
        for control in (QCheckBox(), QRadioButton()):
            with self.subTest(control=type(control).__name__):
                rest = self.render_ring(control, hovered=False)
                hovered = self.render_ring(control, hovered=True)
                self.assertGreaterEqual(
                    contrast_ratio(hovered, WINDOW),
                    contrast_ratio(rest, WINDOW),
                    f"{hovered.name()} on hover, {rest.name()} at rest",
                )

    def assert_edge(self, edge: QColor) -> None:
        if self.high_contrast:
            self.assertEqual(edge.alpha(), 255)
            for channel in ("red", "green", "blue"):
                self.assertAlmostEqual(
                    getattr(edge, channel)(), getattr(EDGE, channel)(), delta=1
                )
            self.assertGreaterEqual(contrast_ratio(edge, WINDOW), 3)
        else:
            self.assertLess(contrast_ratio(edge, WINDOW), 3, edge.name())

    def test_caret_widens(self) -> None:
        if self.high_contrast:
            self.assertGreater(self.caret_width(), self.stock_caret)
        else:
            self.assertEqual(self.caret_width(), self.stock_caret)

    def test_entry_edge(self) -> None:
        self.assert_edge(self.render_left_edge(QLineEdit()))

    def test_button_edge(self) -> None:
        self.assert_edge(self.render_left_edge(QPushButton("OK")))


if __name__ == "__main__":
    unittest.main()
