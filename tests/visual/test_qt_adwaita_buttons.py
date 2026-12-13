# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Regression checks for semantic default dialog actions."""

from __future__ import annotations

import itertools
import math
import os
import unittest
from pathlib import Path

from color_metrics import color_distance
from PyQt6.QtCore import QRect, QSize, Qt
from PyQt6.QtGui import QColor, QFont, QFontInfo, QFontMetrics, QIcon, QImage, QPainter, QPalette
from PyQt6.QtQuick import QQuickItem
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import (
    QApplication,
    QCheckBox,
    QComboBox,
    QDialogButtonBox,
    QPushButton,
    QRadioButton,
    QStyle,
    QStyleOptionButton,
    QStyleOptionComboBox,
    QStyleOptionToolButton,
    QToolButton,
    QWidget,
)
from style_under_test import big_application

WINDOW = QColor("#f4f3f2")
BUTTON = QColor("#deddda")
TEXT = QColor("#202020")
ACCENT = QColor("#3584e4")
# The selection, which no control fill takes.
SELECTION = QColor("#c061cb")
HIGHLIGHTED_TEXT = QColor("#ffffff")
ALIGNMENT_MARKER = QColor("#ff00ff")
# A symbolic icon takes the colour of its ColorScheme-Text class.
SYMBOLIC_ICON = """<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16">
<style id="current-color-scheme">.ColorScheme-Text { color:#000000; }</style>
<rect class="ColorScheme-Text" width="16" height="16" fill="currentColor"/>
</svg>
"""


def image_distance(left: QImage, right: QImage) -> float:
    total = 0.0
    for y in range(left.height()):
        for x in range(left.width()):
            total += color_distance(left.pixelColor(x, y), right.pixelColor(x, y))
    return total / (left.width() * left.height())


class AdwaitaButtonTest(unittest.TestCase):
    """Verify default, destructive, focus, and content states."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.has_depth = os.environ["EXPECTED_DEPTH"] == "1"
        icon_root = Path(os.environ["XDG_DATA_HOME"], "icons")
        actions = icon_root / "hicolor/scalable/actions"
        actions.mkdir(parents=True, exist_ok=True)
        (actions / "big-test-square-symbolic.svg").write_text(
            SYMBOLIC_ICON, encoding="utf-8"
        )
        # Without a platform theme Qt looks for icons in its resources only.
        QIcon.setThemeSearchPaths([str(icon_root), *QIcon.themeSearchPaths()])

    def test_button_labels_are_bold(self) -> None:
        # libadwaita's _buttons.scss sets every button label bold. KDE's font
        # setting names a style, "Medium", which must not hold the label at it.
        text = "Suggested action"
        font = QFont("Noto Sans", 10)
        font.setStyleName("Medium")
        bold = QFont("Noto Sans", 10, QFont.Weight.Bold)
        # noto-fonts, a check dependency, carries both faces.
        self.assertEqual(QFontInfo(font).styleName(), "Medium")
        self.assertGreaterEqual(QFontInfo(bold).weight(), 700)
        expected = QFontMetrics(bold).boundingRect(text).width()
        regular = QFontMetrics(font).boundingRect(text).width()
        self.assertGreater(expected - regular, 3)

        push = QPushButton(text)
        tool = QToolButton()
        tool.setText(text)
        tool.setToolButtonStyle(Qt.ToolButtonStyle.ToolButtonTextOnly)
        combo = QComboBox()
        combo.addItem(text)
        for widget in (push, tool, combo):
            widget.setFont(font)
        style = self.application.style()
        push_option = QStyleOptionButton()
        push.initStyleOption(push_option)
        tool_option = QStyleOptionToolButton()
        tool.initStyleOption(tool_option)
        combo_option = QStyleOptionComboBox()
        combo.initStyleOption(combo_option)
        cases = (
            (push, push_option, QStyle.ControlElement.CE_PushButtonLabel),
            (tool, tool_option, QStyle.ControlElement.CE_ToolButtonLabel),
            (combo, combo_option, QStyle.ControlElement.CE_ComboBoxLabel),
        )
        for widget, option, element in cases:
            with self.subTest(widget=type(widget).__name__):
                option.rect = QRect(0, 0, 400, 34)
                image = QImage(option.rect.size(), QImage.Format.Format_ARGB32_Premultiplied)
                image.fill(Qt.GlobalColor.transparent)
                painter = QPainter(image)
                painter.setFont(font)
                style.drawControl(element, option, painter, widget)
                painter.end()
                ink = [x for x in range(image.width()) if any(image.pixelColor(x, y).alpha() > 64 for y in range(image.height()))]
                self.assertAlmostEqual(ink[-1] - ink[0] + 1, expected, delta=2)
                # The size Qt asks for holds the bold label.
                self.assertGreaterEqual(widget.sizeHint().width(), expected + 2 * 4)

    def render_button(
        self,
        *,
        default: bool,
        role: QDialogButtonBox.ButtonRole = QDialogButtonBox.ButtonRole.AcceptRole,
        enabled: bool = True,
        flat: bool = False,
        focused: bool = False,
        text: str = "",
        icon: QIcon | None = None,
        button_color: QColor = BUTTON,
        button_text_color: QColor = TEXT,
        height: int = 40,
    ) -> QImage:
        button_box = QDialogButtonBox()
        button = QPushButton(text)
        button.setProperty("_kde_no_animations", True)
        button_box.addButton(button, role)
        button.resize(120, height)
        button.setEnabled(enabled)
        button.setFlat(flat)
        button.setDefault(default)

        palette = QPalette(button.palette())
        for group in (
            QPalette.ColorGroup.Active,
            QPalette.ColorGroup.Inactive,
            QPalette.ColorGroup.Disabled,
        ):
            palette.setColor(group, QPalette.ColorRole.Window, WINDOW)
            palette.setColor(group, QPalette.ColorRole.Button, button_color)
            palette.setColor(group, QPalette.ColorRole.WindowText, TEXT)
            palette.setColor(group, QPalette.ColorRole.ButtonText, button_text_color)
            palette.setColor(group, QPalette.ColorRole.Accent, ACCENT)
            palette.setColor(group, QPalette.ColorRole.Highlight, SELECTION)
            palette.setColor(
                group, QPalette.ColorRole.HighlightedText, HIGHLIGHTED_TEXT
            )
        button_box.setPalette(palette)
        button.setPalette(palette)
        button.ensurePolished()
        button.setProperty("_bigAdwaitaButtonVisualFocus", focused)

        option = QStyleOptionButton()
        option.initFrom(button)
        option.rect = QRect(button.rect())
        option.text = text
        if icon:
            option.icon = icon
            option.iconSize = QSize(16, 16)
        option.features = QStyleOptionButton.ButtonFeature.None_
        if default:
            option.features |= QStyleOptionButton.ButtonFeature.DefaultButton
        if flat:
            option.features |= QStyleOptionButton.ButtonFeature.Flat
        if focused:
            option.state |= QStyle.StateFlag.State_HasFocus
            option.state |= QStyle.StateFlag.State_KeyboardFocusChange

        def paint() -> QImage:
            image = QImage(button.size(), QImage.Format.Format_ARGB32_Premultiplied)
            image.fill(WINDOW)
            painter = QPainter(image)
            button.style().drawPrimitive(
                QStyle.PrimitiveElement.PE_PanelButtonCommand,
                option,
                painter,
                button,
            )
            if text or icon:
                button.style().drawControl(
                    QStyle.ControlElement.CE_PushButtonLabel,
                    option,
                    painter,
                    button,
                )
            painter.end()
            return image

        return paint()

    def render_text_tool_button(self, *, height: int = 42) -> QImage:
        button = QToolButton()
        button.setText("Center")
        button.setToolButtonStyle(Qt.ToolButtonStyle.ToolButtonTextOnly)
        button.setAutoRaise(True)
        button.setProperty("_kde_no_animations", True)
        button.resize(120, height)

        palette = QPalette(button.palette())
        for group in (
            QPalette.ColorGroup.Active,
            QPalette.ColorGroup.Inactive,
            QPalette.ColorGroup.Disabled,
        ):
            palette.setColor(group, QPalette.ColorRole.Window, WINDOW)
            palette.setColor(group, QPalette.ColorRole.Button, BUTTON)
            palette.setColor(group, QPalette.ColorRole.WindowText, ALIGNMENT_MARKER)
            palette.setColor(group, QPalette.ColorRole.ButtonText, ALIGNMENT_MARKER)
        button.setPalette(palette)
        button.ensurePolished()

        option = QStyleOptionToolButton()
        option.initFrom(button)
        option.rect = QRect(button.rect())
        option.text = button.text()
        option.toolButtonStyle = Qt.ToolButtonStyle.ToolButtonTextOnly

        image = QImage(button.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(WINDOW)
        painter = QPainter(image)
        button.style().drawPrimitive(
            QStyle.PrimitiveElement.PE_PanelButtonTool,
            option,
            painter,
            button,
        )
        button.style().drawControl(
            QStyle.ControlElement.CE_ToolButtonLabel,
            option,
            painter,
            button,
        )
        painter.end()
        return image

    def render_combo_box(self, *, height: int = 29) -> QImage:
        combo = QComboBox()
        combo.addItem("Pode ver e modificar o conteúdo")
        combo.setProperty("_kde_no_animations", True)
        combo.resize(180, height)

        palette = QPalette(combo.palette())
        for group in (
            QPalette.ColorGroup.Active,
            QPalette.ColorGroup.Inactive,
            QPalette.ColorGroup.Disabled,
        ):
            palette.setColor(group, QPalette.ColorRole.Window, WINDOW)
            palette.setColor(group, QPalette.ColorRole.Button, BUTTON)
            palette.setColor(group, QPalette.ColorRole.WindowText, ALIGNMENT_MARKER)
            palette.setColor(group, QPalette.ColorRole.ButtonText, ALIGNMENT_MARKER)
        combo.setPalette(palette)
        combo.ensurePolished()

        option = QStyleOptionComboBox()
        option.initFrom(combo)
        option.rect = QRect(combo.rect())
        option.currentText = combo.currentText()
        option.editable = False
        option.frame = True
        option.subControls = QStyle.SubControl.SC_All

        image = QImage(combo.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(WINDOW)
        painter = QPainter(image)
        combo.style().drawComplexControl(
            QStyle.ComplexControl.CC_ComboBox,
            option,
            painter,
            combo,
        )
        combo.style().drawControl(
            QStyle.ControlElement.CE_ComboBoxLabel,
            option,
            painter,
            combo,
        )
        painter.end()
        return image

    @staticmethod
    def marker_vertical_center(image: QImage) -> float:
        rows = [
            y
            for y in range(image.height())
            for x in range(image.width())
            if image.pixelColor(x, y).red() > 180
            and image.pixelColor(x, y).blue() > 180
            and image.pixelColor(x, y).green() < 100
        ]
        if not rows:
            raise AssertionError("alignment marker text was not rendered")
        return (min(rows) + max(rows)) / 2

    @classmethod
    def face_centred_text_rows(cls, text: str, size: QSize) -> set[float]:
        """Where the text's ink sits when its line is centred on a raised face.

        The face leaves 2 pixels of room above it and 5 below. A line that
        cannot be centred exactly may round either way.
        """
        face_top = 2
        face_height = size.height() - face_top - 5
        line_height = QFontMetrics(QApplication.font()).height()
        ideal_top = face_top + (face_height - line_height) / 2
        centres = set()
        for top in {math.floor(ideal_top), math.ceil(ideal_top)}:
            image = QImage(size, QImage.Format.Format_ARGB32_Premultiplied)
            image.fill(WINDOW)
            painter = QPainter(image)
            painter.setPen(ALIGNMENT_MARKER)
            painter.drawText(
                QRect(0, top, size.width(), line_height),
                Qt.AlignmentFlag.AlignLeft | Qt.AlignmentFlag.AlignTop,
                text,
            )
            painter.end()
            centres.add(cls.marker_vertical_center(image))
        return centres

    @staticmethod
    def center_color(image: QImage) -> QColor:
        return image.pixelColor(image.width() // 2, image.height() // 2)

    @staticmethod
    def edge_difference(left: QImage, right: QImage) -> float:
        samples = []
        for y in range(2, left.height() - 2):
            for x in range(2, left.width() - 2):
                if x < 7 or x >= left.width() - 7 or y < 7 or y >= left.height() - 7:
                    samples.append(
                        color_distance(left.pixelColor(x, y), right.pixelColor(x, y))
                    )
        return max(samples, default=0.0)



    def test_dialog_destructive_answer_wears_libadwaita_red(self) -> None:
        # As GTK's destructive-action: libadwaita's destructive fill, white label.
        box = QDialogButtonBox(
            QDialogButtonBox.StandardButton.Discard
            | QDialogButtonBox.StandardButton.Cancel
        )
        box.resize(320, 50)
        box.show()
        QTest.qWaitForWindowExposed(box)
        discard = box.button(QDialogButtonBox.StandardButton.Discard)
        cancel = box.button(QDialogButtonBox.StandardButton.Cancel)
        image = box.grab().toImage()
        red = image.pixelColor(discard.geometry().left() + 6, discard.geometry().center().y())
        gray = image.pixelColor(cancel.geometry().left() + 6, cancel.geometry().center().y())
        box.close()
        self.assertGreater(red.red() - red.green(), 120, red.name())
        self.assertLess(abs(gray.red() - gray.green()), 20, gray.name())
    def test_disabled_radio_keeps_a_dimmed_accent_from_a_flat_palette(self) -> None:
        # Kirigami gives Qt Quick controls a palette whose every group holds the
        # disabled colours, the accent among them dimmed to the window's tone; a
        # checked disabled radio still shows the dimmed application accent.
        original = QPalette(self.application.palette())
        app_palette = QPalette(original)
        app_palette.setColor(QPalette.ColorGroup.Active, QPalette.ColorRole.Accent, ACCENT)
        self.application.setPalette(app_palette)
        try:
            flat = QPalette()
            for group in (
                QPalette.ColorGroup.Active,
                QPalette.ColorGroup.Inactive,
                QPalette.ColorGroup.Disabled,
            ):
                for role, color in (
                    (QPalette.ColorRole.Window, "#2e2e32"),
                    (QPalette.ColorRole.Base, "#222227"),
                    (QPalette.ColorRole.WindowText, "#8a8a8c"),
                    (QPalette.ColorRole.Highlight, "#2e2e32"),
                    (QPalette.ColorRole.Accent, "#2e2e32"),
                    (QPalette.ColorRole.HighlightedText, "#8a8a8c"),
                ):
                    flat.setColor(group, role, QColor(color))
            flat.setCurrentColorGroup(QPalette.ColorGroup.Disabled)
            radio = QRadioButton()

            def rendered(style_object) -> QImage:
                option = QStyleOptionButton()
                option.initFrom(radio)
                option.palette = flat
                option.state = QStyle.StateFlag.State_On
                option.rect = QRect(0, 0, 20, 20)
                option.styleObject = style_object
                image = QImage(20, 20, QImage.Format.Format_ARGB32_Premultiplied)
                image.fill(QColor("#2e2e32"))
                painter = QPainter(image)
                radio.style().drawPrimitive(
                    QStyle.PrimitiveElement.PE_IndicatorRadioButton,
                    option,
                    painter,
                    None,
                )
                painter.end()
                return image

            def bluest(image: QImage) -> QColor:
                return max(
                    (image.pixelColor(x, y) for y in range(20) for x in range(20)),
                    key=lambda c: c.blue() - c.red(),
                )

            item = QQuickItem()
            quick = bluest(rendered(item))
            # Dimmed: blue, but short of the accent itself.
            self.assertGreater(quick.blue() - quick.red(), 30, quick.name())
            self.assertGreater(color_distance(quick, ACCENT), 40, quick.name())
            # A widget's own palette, flat as it may be, stays its own.
            own = bluest(rendered(radio))
            self.assertLess(own.blue() - own.red(), 30, own.name())
        finally:
            self.application.setPalette(original)
    def test_check_indicator_size(self) -> None:
        # libadwaita's check and radio: 14 px plus 3 px of padding each side.
        style = self.application.style()
        for metric in (
            QStyle.PixelMetric.PM_IndicatorWidth,
            QStyle.PixelMetric.PM_IndicatorHeight,
            QStyle.PixelMetric.PM_ExclusiveIndicatorWidth,
            QStyle.PixelMetric.PM_ExclusiveIndicatorHeight,
        ):
            with self.subTest(metric=metric):
                self.assertEqual(style.pixelMetric(metric, None, QCheckBox()), 20)

    def test_default_button_fills_with_the_accent(self) -> None:
        """The primary action is painted as GTK paints suggested-action."""
        neutral = self.render_button(default=False)
        default = self.render_button(default=True)
        default_fill = self.center_color(default)

        # At rest it is the accent itself: BigStyle measured its label on that.
        self.assertLess(color_distance(default_fill, ACCENT), 3)
        self.assertGreater(color_distance(default_fill, self.center_color(neutral)), 60)

    def test_checked_marks_fill_with_the_accent(self) -> None:
        for control in (QCheckBox(), QRadioButton()):
            with self.subTest(control=type(control).__name__):
                control.setChecked(True)
                control.setProperty("_kde_no_animations", True)
                palette = QPalette(control.palette())
                palette.setColor(QPalette.ColorRole.Accent, ACCENT)
                palette.setColor(QPalette.ColorRole.Highlight, SELECTION)
                control.setPalette(palette)
                control.resize(40, 40)
                image = control.grab().toImage()
                pixels = [
                    image.pixelColor(x, y)
                    for y in range(image.height())
                    for x in range(image.width())
                ]
                self.assertTrue(any(color_distance(p, ACCENT) < 24 for p in pixels))
                self.assertFalse(any(color_distance(p, SELECTION) < 60 for p in pixels))

    def test_marks_stay_readable_on_a_light_accent(self) -> None:
        """HighlightedText suits Highlight; on a yellow accent marks and labels turn dark."""
        default_button = QPushButton("OK")
        default_button.setDefault(True)
        for control in (QCheckBox(), QRadioButton(), default_button):
            with self.subTest(control=type(control).__name__):
                if control is not default_button:
                    control.setChecked(True)
                control.setProperty("_kde_no_animations", True)
                palette = QPalette(control.palette())
                palette.setColor(QPalette.ColorRole.Accent, QColor("#f6d32d"))
                palette.setColor(QPalette.ColorRole.Highlight, QColor("#1c71d8"))
                palette.setColor(QPalette.ColorRole.HighlightedText, QColor("#ffffff"))
                control.setPalette(palette)
                control.resize(40, 40)
                image = control.grab().toImage()
                pixels = [
                    image.pixelColor(x, y)
                    for y in range(image.height())
                    for x in range(image.width())
                ]
                self.assertTrue(
                    any(color_distance(p, QColor("#000000")) < 60 for p in pixels)
                )

    def test_button_roles_other_than_destructive_keep_neutral_look(self) -> None:
        neutral = self.render_button(default=False)
        for role in (
            QDialogButtonBox.ButtonRole.RejectRole,
            QDialogButtonBox.ButtonRole.ActionRole,
        ):
            with self.subTest(role=role.name):
                other = self.render_button(default=False, role=role)
                self.assertLess(image_distance(neutral, other), 4)

    def test_focus_rings_a_default_button(self) -> None:
        default = self.render_button(default=True)
        default_focused = self.render_button(default=True, focused=True)

        self.assertGreater(self.edge_difference(default, default_focused), 12)
        self.assertLess(
            color_distance(
                self.center_color(default), self.center_color(default_focused)
            ),
            4,
        )

    def test_disabled_default_keeps_its_accent_dimmed(self) -> None:
        neutral = self.render_button(default=False, enabled=False)
        default = self.render_button(default=True, enabled=False)
        distance = color_distance(
            self.center_color(neutral), self.center_color(default)
        )
        self.assertGreater(distance, 12)
        self.assertGreater(self.edge_difference(neutral, default), 4)

    def test_flat_default_stays_neutral_while_idle(self) -> None:
        neutral = self.render_button(default=False, flat=True)
        default = self.render_button(default=True, flat=True)
        self.assertLess(image_distance(neutral, default), 4)

    def test_default_label_takes_accent_label(self) -> None:
        default = self.render_button(default=True, text="Enter")
        # The label is drawn in the accent's own text colour, never the window's.
        interior = [
            default.pixelColor(x, y)
            for y in range(10, default.height() - 10)
            for x in range(12, default.width() - 12)
        ]
        self.assertLess(
            min(color_distance(pixel, HIGHLIGHTED_TEXT) for pixel in interior), 40
        )
        self.assertGreater(min(color_distance(pixel, TEXT) for pixel in interior), 60)

    def test_default_icon_takes_accent_label(self) -> None:
        icon = QIcon.fromTheme("big-test-square-symbolic")
        self.assertEqual(icon.name(), "big-test-square-symbolic")
        default = self.render_button(default=True, icon=icon)
        self.assertLess(
            color_distance(self.center_color(default), HIGHLIGHTED_TEXT), 40
        )

    def test_neutral_button_face_follows_the_mode(self) -> None:
        raised = self.render_button(default=False)
        flat = self.render_button(default=False, flat=True)
        # Under depth a resting face is the palette's button colour, which
        # BigStyle sets lighter than the plane; otherwise a tint of the plane.
        expected_raised = (
            BUTTON
            if self.has_depth
            else QColor(
                round(WINDOW.red() * 0.90 + TEXT.red() * 0.10),
                round(WINDOW.green() * 0.90 + TEXT.green() * 0.10),
                round(WINDOW.blue() * 0.90 + TEXT.blue() * 0.10),
            )
        )

        self.assertLess(color_distance(self.center_color(raised), expected_raised), 4)
        self.assertLess(color_distance(self.center_color(flat), WINDOW), 4)

    def test_explicit_semantic_button_surface_remains_opaque(self) -> None:
        semantic = self.render_button(
            default=False,
            button_color=ACCENT,
            button_text_color=HIGHLIGHTED_TEXT,
        )
        fill = self.center_color(semantic)
        self.assertLess(color_distance(fill, ACCENT), 45)
        self.assertGreater(color_distance(fill, WINDOW), 100)

    def test_elevated_button_uses_balanced_depth_height(self) -> None:
        if not self.has_depth:
            return

        button = QPushButton("Action")
        button.ensurePolished()
        option = QStyleOptionButton()
        option.initFrom(button)
        option.text = button.text()
        size = button.style().sizeFromContents(
            QStyle.ContentsType.CT_PushButton,
            option,
            QSize(40, 16),
            button,
        )

        self.assertEqual(size.height(), 36)

    def test_elevated_button_text_centred_on_face(self) -> None:
        if not self.has_depth:
            return

        image = self.render_button(
            default=False,
            text="Center",
            button_text_color=ALIGNMENT_MARKER,
            height=36,
        )

        self.assertIn(
            self.marker_vertical_center(image),
            self.face_centred_text_rows("Center", image.size()),
        )

    def test_elevated_tool_button_text_centred(self) -> None:
        if not self.has_depth:
            return

        image = self.render_text_tool_button(height=36)

        self.assertIn(
            self.marker_vertical_center(image),
            self.face_centred_text_rows("Center", image.size()),
        )

    def test_elevated_combo_text_centred_on_face(self) -> None:
        if not self.has_depth:
            return

        image = self.render_combo_box()

        self.assertIn(
            self.marker_vertical_center(image),
            self.face_centred_text_rows(
                "Pode ver e modificar o conteúdo", image.size()
            ),
        )

    def test_elevated_combo_arrow_centred_on_face(self) -> None:
        if not self.has_depth:
            return

        combo = QComboBox()
        combo.addItem("Value")
        combo.resize(180, 29)
        combo.ensurePolished()
        option = QStyleOptionComboBox()
        option.initFrom(combo)
        option.rect = QRect(combo.rect())
        option.currentText = combo.currentText()
        option.editable = False
        option.frame = True

        arrow_rect = combo.style().subControlRect(
            QStyle.ComplexControl.CC_ComboBox,
            option,
            QStyle.SubControl.SC_ComboBoxArrow,
            combo,
        )

        self.assertEqual(arrow_rect.center().y(), 13)

    def test_elevated_cast_fades_downward(self) -> None:
        if not self.has_depth:
            return

        image = self.render_button(default=False)
        x = image.width() // 2
        # The rows under the face, inside the margin the style reserves for it.
        profile = [
            color_distance(image.pixelColor(x, y), WINDOW)
            for y in range(image.height() - 4, image.height())
        ]
        self.assertGreater(profile[0], 2)
        for upper, lower in itertools.pairwise(profile):
            self.assertGreaterEqual(upper + 0.5, lower)
        self.assertLess(profile[-1], 2)

    def test_first_hover_fades_in(self) -> None:
        button = QPushButton("Hover")
        button.resize(120, 40)
        button.show()
        QTest.qWait(50)
        idle = button.grab().toImage()

        button.setAttribute(Qt.WidgetAttribute.WA_UnderMouse, True)
        first = button.grab().toImage()
        QTest.qWait(600)
        hovered = button.grab().toImage()
        button.close()

        change = image_distance(idle, hovered)
        self.assertGreater(change, 0)
        self.assertLess(image_distance(idle, first), change / 2)

    def test_checked_box_shows_at_once(self) -> None:
        def first_frame(animated: bool) -> QImage:
            page = QWidget()
            box = QCheckBox("Checked", page)
            box.setChecked(True)
            box.setProperty("_kde_no_animations", not animated)
            page.resize(120, 40)
            page.show()
            image = page.grab().toImage()
            page.close()
            return image

        self.assertEqual(image_distance(first_frame(True), first_frame(False)), 0)


if __name__ == "__main__":
    unittest.main()
