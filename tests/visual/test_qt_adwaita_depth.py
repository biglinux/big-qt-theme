# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Minimal contracts for depth as a color- and geometry-preserving overlay."""

from __future__ import annotations

import math
import os
import unittest

from PyQt6.QtCore import QRect
from PyQt6.QtGui import QColor, QImage, QPainter, QPalette
from PyQt6.QtWidgets import (
    QAbstractSpinBox,
    QLineEdit,
    QPushButton,
    QSpinBox,
    QStyle,
    QStyleOptionButton,
    QStyleOptionSpinBox,
    QStyleOptionTab,
    QTabBar,
)
from style_under_test import big_application

WINDOW = QColor("#eff1f5")
BUTTON = QColor("#ffffff")
TEXT = QColor("#4c4f69")
ACCENT = QColor("#1e66f5")
ACCENT_TEXT = QColor("#eff1f5")
# DepthWellTone, as run_style_contract_test.py sets it.
WELL = QColor(40, 60, 80)


def color_distance(left: QColor, right: QColor) -> float:
    return math.sqrt(
        (left.red() - right.red()) ** 2
        + (left.green() - right.green()) ** 2
        + (left.blue() - right.blue()) ** 2
    )


def lightness(color: QColor) -> float:
    return 0.2126 * color.red() + 0.7152 * color.green() + 0.0722 * color.blue()


class AdwaitaDepthTest(unittest.TestCase):
    """Depth may change edge lighting, never semantic color or control meaning."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.has_depth = os.environ["EXPECTED_DEPTH"] == "1"

    @staticmethod
    def palette() -> QPalette:
        palette = QPalette()
        for group in (
            QPalette.ColorGroup.Active,
            QPalette.ColorGroup.Inactive,
            QPalette.ColorGroup.Disabled,
        ):
            palette.setColor(group, QPalette.ColorRole.Window, WINDOW)
            palette.setColor(group, QPalette.ColorRole.Base, BUTTON)
            palette.setColor(group, QPalette.ColorRole.Button, BUTTON)
            palette.setColor(group, QPalette.ColorRole.WindowText, TEXT)
            palette.setColor(group, QPalette.ColorRole.ButtonText, TEXT)
            palette.setColor(group, QPalette.ColorRole.Accent, ACCENT)
            palette.setColor(group, QPalette.ColorRole.Highlight, ACCENT)
            palette.setColor(group, QPalette.ColorRole.HighlightedText, ACCENT_TEXT)
        return palette

    def render_button(
        self,
        *,
        default: bool = False,
        flat: bool = False,
        pressed: bool = False,
    ) -> QImage:
        button = QPushButton("Action")
        button.setProperty("_kde_no_animations", True)
        button.resize(120, 42)
        button.setPalette(self.palette())
        button.ensurePolished()

        option = QStyleOptionButton()
        option.initFrom(button)
        option.rect = QRect(button.rect())
        option.features = QStyleOptionButton.ButtonFeature.None_
        if default:
            option.features |= QStyleOptionButton.ButtonFeature.DefaultButton
        if flat:
            option.features |= QStyleOptionButton.ButtonFeature.Flat
        if pressed:
            option.state |= QStyle.StateFlag.State_Sunken

        image = QImage(button.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(WINDOW)
        painter = QPainter(image)
        button.style().drawPrimitive(
            QStyle.PrimitiveElement.PE_PanelButtonCommand,
            option,
            painter,
            button,
        )
        painter.end()
        return image

    def render_document_tab(self, *, selected: bool) -> QImage:
        tab_bar = QTabBar()
        tab_bar.setDocumentMode(True)
        tab_bar.setPalette(self.palette())
        tab_bar.resize(160, 38)
        tab_bar.ensurePolished()

        option = QStyleOptionTab()
        option.initFrom(tab_bar)
        option.rect = QRect(tab_bar.rect())
        option.shape = QTabBar.Shape.RoundedNorth
        option.position = QStyleOptionTab.TabPosition.OnlyOneTab
        if selected:
            option.state |= QStyle.StateFlag.State_Selected

        image = QImage(tab_bar.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(WINDOW)
        painter = QPainter(image)
        tab_bar.style().drawControl(
            QStyle.ControlElement.CE_TabBarTabShape,
            option,
            painter,
            tab_bar,
        )
        painter.end()
        return image

    def test_polish_keeps_semantic_palette(self) -> None:
        button = QPushButton("Action")
        expected = self.palette()
        button.setPalette(expected)
        button.ensurePolished()
        actual = button.palette()
        for role in (
            QPalette.ColorRole.Window,
            QPalette.ColorRole.Button,
            QPalette.ColorRole.ButtonText,
            QPalette.ColorRole.Highlight,
            QPalette.ColorRole.HighlightedText,
        ):
            self.assertEqual(
                actual.color(QPalette.ColorGroup.Active, role),
                expected.color(QPalette.ColorGroup.Active, role),
            )

    def test_default_action_fills_with_the_accent(self) -> None:
        """The relief lights the face; the face itself is the accent, as in GTK."""
        neutral = self.render_button()
        default = self.render_button(default=True)
        center = neutral.rect().center()
        default_fill = default.pixelColor(center)
        self.assertLess(color_distance(default_fill, ACCENT), 40)
        self.assertGreater(
            color_distance(default_fill, neutral.pixelColor(center)), 120
        )

    def test_resting_face_is_lit_from_above(self) -> None:
        if not self.has_depth:
            return
        image = self.render_button()
        x = image.width() // 2
        # The face spans rows 2 to height - 5; the cast lives below it.
        top = image.pixelColor(x, 4)
        bottom = image.pixelColor(x, image.height() - 8)
        self.assertGreater(lightness(top), lightness(bottom) + 3)
        self.assertLess(color_distance(image.pixelColor(x, 0), WINDOW), 2)
        self.assertLess(
            lightness(image.pixelColor(x, image.height() - 4)), lightness(WINDOW) - 2
        )

    def test_pressed_face_has_walls(self) -> None:
        if not self.has_depth:
            return
        pressed = self.render_button(pressed=True)
        column = pressed.width() // 2
        centre = pressed.pixelColor(column, pressed.height() // 2)
        upper = pressed.pixelColor(column, 5)
        lower = pressed.pixelColor(column, pressed.height() - 8)
        self.assertLess(lightness(upper), lightness(centre))
        self.assertGreater(lightness(lower), lightness(centre))

    def test_flat_button_casts_nothing(self) -> None:
        image = self.render_button(flat=True)
        x = image.width() // 2
        self.assertLess(
            color_distance(image.pixelColor(image.rect().center()), WINDOW), 4
        )
        self.assertLess(
            color_distance(image.pixelColor(x, image.height() - 2), WINDOW), 2
        )

    def test_inactive_document_tab_lies_in_strip(self) -> None:
        image = self.render_document_tab(selected=False)
        fill = image.pixelColor(image.width() // 2, image.height() // 2)
        self.assertLess(color_distance(fill, WINDOW), 2)

    def test_hovered_spin_button_on_entry_fill(self) -> None:
        entry = QLineEdit()
        entry.setPalette(self.palette())
        entry.resize(160, 38)
        entry_fill = entry.grab().toImage().pixelColor(8, 19)
        if self.has_depth:
            self.assertLess(color_distance(entry_fill, WELL), 2, entry_fill.name())

        spin_box = QSpinBox()
        spin_box.setProperty("_kde_no_animations", True)
        spin_box.setPalette(self.palette())
        spin_box.resize(160, 38)
        spin_box.ensurePolished()

        option = QStyleOptionSpinBox()
        option.initFrom(spin_box)
        option.rect = QRect(spin_box.rect())
        option.frame = True
        option.subControls = QStyle.SubControl.SC_All
        option.activeSubControls = QStyle.SubControl.SC_SpinBoxUp
        option.state |= QStyle.StateFlag.State_MouseOver
        option.stepEnabled = (
            QAbstractSpinBox.StepEnabledFlag.StepUpEnabled
            | QAbstractSpinBox.StepEnabledFlag.StepDownEnabled
        )
        image = QImage(spin_box.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(WINDOW)
        painter = QPainter(image)
        spin_box.style().drawComplexControl(
            QStyle.ComplexControl.CC_SpinBox, option, painter, spin_box
        )
        painter.end()

        up = spin_box.style().subControlRect(
            QStyle.ComplexControl.CC_SpinBox,
            option,
            QStyle.SubControl.SC_SpinBoxUp,
            spin_box,
        )
        # The entry's fill, under a hover overlay of a few percent of the text.
        fill = image.pixelColor(up.left() + 4, up.center().y())
        self.assertLess(
            color_distance(fill, entry_fill),
            40,
            f"{fill.name()} on {entry_fill.name()}",
        )


if __name__ == "__main__":
    unittest.main()
