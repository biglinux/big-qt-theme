# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""The tonal and moulded button looks BigStyle can ask for."""

from __future__ import annotations

import os
import unittest

from PyQt6.QtGui import QAction, QColor, QPalette
from PyQt6.QtWidgets import (
    QComboBox,
    QHBoxLayout,
    QPushButton,
    QToolBar,
    QVBoxLayout,
    QWidget,
)
from style_under_test import big_application

WINDOW = (224, 229, 236)
BUTTON = (227, 233, 246)
BUTTON_TEXT = (29, 79, 174)
TEXT = (40, 40, 40)
ACCENT = (44, 100, 210)
# The selection, which no control fill takes.
SELECTION = (192, 97, 203)
HIGHLIGHTED_TEXT = (255, 255, 255)
# DepthCastOffset + DepthCastBlur / 2, as run_style_contract_test.py sets them.
MOULD_REACH = 3 + 7 // 2
# A toolbar's buttons cast the shorter mould, offset 2 and blur 4, in the
# height a flat button has under depth.
TOOLBAR_MOULD_REACH = 2 + 4 // 2
DEPTH_BUTTON_HEIGHT = 38


def lightness(color: tuple[int, int, int]) -> float:
    return 0.2126 * color[0] + 0.7152 * color[1] + 0.0722 * color[2]


class ButtonLooksTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.look = os.environ["EXPECTED_BUTTONS"]
        palette = QPalette()
        for group in (
            QPalette.ColorGroup.Active,
            QPalette.ColorGroup.Inactive,
            QPalette.ColorGroup.Disabled,
        ):
            for role, rgb in (
                (QPalette.ColorRole.Window, WINDOW),
                (QPalette.ColorRole.WindowText, TEXT),
                (QPalette.ColorRole.Base, (255, 255, 255)),
                (QPalette.ColorRole.Text, TEXT),
                (QPalette.ColorRole.Button, BUTTON),
                (QPalette.ColorRole.ButtonText, BUTTON_TEXT),
                (QPalette.ColorRole.Accent, ACCENT),
                (QPalette.ColorRole.Highlight, SELECTION),
                (QPalette.ColorRole.HighlightedText, HIGHLIGHTED_TEXT),
            ):
                palette.setColor(group, role, QColor(*rgb))

        window = QWidget()
        window.setPalette(palette)
        window.setAutoFillBackground(True)
        toolbar = QToolBar()
        cls.toggle_action = QAction("Toggle")
        cls.toggle_action.setCheckable(True)
        cls.toggle_action.setChecked(True)
        cls.rest_action = QAction("Rest")
        toolbar.addAction(cls.toggle_action)
        toolbar.addAction(cls.rest_action)
        row = QHBoxLayout()
        row.setSpacing(12)
        cls.button = QPushButton("Action")
        cls.checked = QPushButton("On")
        cls.checked.setCheckable(True)
        cls.checked.setChecked(True)
        cls.combo = QComboBox()
        cls.combo.addItem("Choice")
        for widget in (cls.button, cls.checked, cls.combo):
            widget.setMinimumWidth(120)
            row.addWidget(widget)
        column = QVBoxLayout(window)
        column.setContentsMargins(24, 24, 24, 24)
        column.addWidget(toolbar)
        column.addLayout(row)
        window.show()
        for widget in window.findChildren(QWidget):
            widget.setProperty("_kde_no_animations", True)
        cls.application.processEvents()
        cls.window = window
        cls.toolbar = toolbar
        cls.image = window.grab().toImage()

    @classmethod
    def tearDownClass(cls) -> None:
        cls.window.close()

    def pixel(self, x: int, y: int) -> tuple[int, int, int]:
        color = self.image.pixelColor(x, y)
        return color.red(), color.green(), color.blue()

    def face_pixel(self, widget: QWidget) -> tuple[int, int, int]:
        """A pixel of the face beside the label, clear of the relief's room."""
        geometry = widget.geometry()
        return self.pixel(geometry.left() + MOULD_REACH + 4, geometry.center().y())

    def tool_button(self, action: QAction) -> QWidget:
        button = self.toolbar.widgetForAction(action)
        self.assertIsNotNone(button)
        return button

    def require(self, look: str) -> None:
        if self.look != look:
            self.skipTest(f"{look} look only")

    def test_tonal_face_is_button_colour(self) -> None:
        self.require("tonal")
        self.assertEqual(self.face_pixel(self.button), BUTTON)
        self.assertEqual(self.face_pixel(self.combo), BUTTON)

    def test_tonal_checked_is_accent(self) -> None:
        self.require("tonal")
        self.assertEqual(self.face_pixel(self.checked), ACCENT)
        geometry = self.checked.geometry()
        label = [
            self.pixel(x, geometry.center().y())
            for x in range(geometry.center().x() - 12, geometry.center().x() + 12)
        ]
        self.assertGreater(max(lightness(color) for color in label), 230)

    def test_tonal_toolbar_toggle_is_accent(self) -> None:
        self.require("tonal")
        toggle = (
            self.tool_button(self.toggle_action)
            .geometry()
            .translated(self.toolbar.pos())
        )
        self.assertEqual(self.pixel(toggle.left() + 3, toggle.center().y()), ACCENT)

    def test_tonal_toolbar_button_is_faced(self) -> None:
        self.require("tonal")
        rest = (
            self.tool_button(self.rest_action).geometry().translated(self.toolbar.pos())
        )
        self.assertEqual(self.pixel(rest.left() + 3, rest.center().y()), BUTTON)

    def test_tonal_takes_raised_room(self) -> None:
        self.require("tonal")
        self.assertEqual(self.button.height(), DEPTH_BUTTON_HEIGHT)
        self.assertEqual(
            self.tool_button(self.rest_action).height(), DEPTH_BUTTON_HEIGHT
        )
        geometry = self.button.geometry()
        x = geometry.center().x()
        # The face keeps a raised one's margins: two pixels above, five below.
        self.assertEqual(self.pixel(x, geometry.top() + 1), WINDOW)
        self.assertEqual(self.pixel(x, geometry.top() + 4), BUTTON)
        self.assertEqual(self.pixel(x, geometry.bottom() - 3), WINDOW)
        self.assertEqual(self.pixel(x, geometry.bottom() - 7), BUTTON)

    def test_moulded_face_is_plane(self) -> None:
        self.require("moulded")
        self.assertEqual(self.face_pixel(self.button), WINDOW)

    def test_moulded_light_above_shade_below(self) -> None:
        self.require("moulded")
        geometry = self.button.geometry()
        x = geometry.center().x()
        # Both sample the button's own room, so its shadows are not clipped there.
        above = self.pixel(x, geometry.top() + MOULD_REACH - 2)
        below = self.pixel(x, geometry.bottom() - MOULD_REACH + 2)
        left = self.pixel(geometry.left() + MOULD_REACH - 2, geometry.center().y())
        right = self.pixel(geometry.right() - MOULD_REACH + 2, geometry.center().y())
        self.assertGreater(lightness(above), lightness(WINDOW) + 3)
        self.assertGreater(lightness(left), lightness(WINDOW) + 3)
        self.assertLess(lightness(below), lightness(WINDOW) - 3)
        self.assertLess(lightness(right), lightness(WINDOW) - 3)

    def test_moulded_toolbar_button_is_moulded(self) -> None:
        self.require("moulded")
        rest = (
            self.tool_button(self.rest_action).geometry().translated(self.toolbar.pos())
        )
        x = rest.center().x()
        plane = self.pixel(rest.left() - 2, rest.center().y())
        above = self.pixel(x, rest.top() + TOOLBAR_MOULD_REACH - 2)
        below = self.pixel(x, rest.bottom() - TOOLBAR_MOULD_REACH + 2)
        self.assertGreater(lightness(above), lightness(plane) + 3)
        self.assertLess(lightness(below), lightness(plane) - 3)
        self.assertEqual(rest.height(), DEPTH_BUTTON_HEIGHT)

    def test_moulded_checked_is_carved(self) -> None:
        self.require("moulded")
        geometry = self.checked.geometry()
        y = geometry.center().y()
        centre = self.pixel(geometry.left() + MOULD_REACH + 12, y)
        inside_left = self.pixel(geometry.left() + MOULD_REACH + 1, y)
        inside_right = self.pixel(geometry.right() - MOULD_REACH - 1, y)
        self.assertLess(lightness(inside_left), lightness(centre) - 3)
        self.assertGreater(lightness(inside_right), lightness(centre) + 3)


if __name__ == "__main__":
    unittest.main()
