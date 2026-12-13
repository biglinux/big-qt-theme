# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Regression checks for Adwaita surface and scrollbar contracts."""

from __future__ import annotations

import os
import unittest

from color_metrics import color_distance
from PyQt6.QtCore import QRect, QSize, Qt
from PyQt6.QtGui import QColor, QImage, QPainter, QPalette, QRegion
from PyQt6.QtWidgets import (
    QDockWidget,
    QFrame,
    QLineEdit,
    QListView,
    QListWidget,
    QMenu,
    QMenuBar,
    QProgressBar,
    QStyle,
    QStyleOptionMenuItem,
    QStyleOptionProgressBar,
    QStyleOptionTab,
    QStyleOptionToolButton,
    QStyleOptionViewItem,
    QTabBar,
    QToolBar,
    QToolButton,
    QWidget,
)
from style_under_test import big_application


class KFilePlacesView(QListWidget):
    """Expose the KDE Places sidebar class used by Dolphin and file dialogs."""


class KItemListContainer(QListWidget):
    """Expose the Dolphin file canvas class the style recognises."""


def rendered_item_view_image(
    side_panel: QListView,
    option: QStyleOptionViewItem,
    state: QStyle.StateFlag,
) -> QImage:
    state_option = QStyleOptionViewItem(option)
    state_option.state |= state
    image_size = QSize(side_panel.viewport().width(), state_option.rect.height())
    image = QImage(image_size, QImage.Format.Format_ARGB32_Premultiplied)
    image.fill(QColor("#ffffff"))
    painter = QPainter(image)
    side_panel.style().drawPrimitive(
        QStyle.PrimitiveElement.PE_PanelItemViewItem,
        state_option,
        painter,
        None,
    )
    painter.end()
    return image


def rendered_item_view_center(
    side_panel: QListView,
    option: QStyleOptionViewItem,
    state: QStyle.StateFlag,
) -> QColor:
    return rendered_item_view_image(side_panel, option, state).pixelColor(
        option.rect.center()
    )


class AdwaitaSurfaceTest(unittest.TestCase):
    """Verify Adwaita menus, panels, toolbars, and tabs."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.current_tint = int(os.environ["EXPECTED_SIDEBAR_CURRENT_TINT"])
        cls.is_compact = os.environ.get("EXPECTED_COMPACT", "0") == "1"

    def test_menu_density_follows_compact_mode(self) -> None:
        style = self.application.style()

        menu = QMenu()
        menu.ensurePolished()
        menu_option = QStyleOptionMenuItem()
        menu_option.initFrom(menu)
        menu_option.menuItemType = QStyleOptionMenuItem.MenuItemType.Normal
        menu_option.text = "Open"
        menu_item_size = style.sizeFromContents(
            QStyle.ContentsType.CT_MenuItem, menu_option, QSize(), menu
        )
        separator_option = QStyleOptionMenuItem(menu_option)
        separator_option.menuItemType = QStyleOptionMenuItem.MenuItemType.Separator
        separator_option.text = ""
        separator_size = style.sizeFromContents(
            QStyle.ContentsType.CT_MenuItem,
            separator_option,
            QSize(2, 2),
            menu,
        )
        menu_margins = (
            style.pixelMetric(QStyle.PixelMetric.PM_MenuHMargin, None, menu),
            style.pixelMetric(QStyle.PixelMetric.PM_MenuVMargin, None, menu),
        )

        menu_bar = QMenuBar()
        menu_bar.ensurePolished()
        menu_bar_option = QStyleOptionMenuItem()
        menu_bar_option.initFrom(menu_bar)
        menu_bar_option.text = "File"
        text_height = menu_bar_option.fontMetrics.height()
        menu_bar_size = style.sizeFromContents(
            QStyle.ContentsType.CT_MenuBarItem,
            menu_bar_option,
            QSize(40, text_height),
            menu_bar,
        )

        if self.is_compact:
            self.assertEqual(menu_item_size.height(), 26)
            self.assertEqual(menu_margins, (2, 12))
            self.assertEqual(separator_size.height(), 8)
            self.assertEqual(menu_bar_size.height(), text_height + 1)
        else:
            self.assertEqual(menu_item_size.height(), 28)
            self.assertEqual(menu_margins, (4, 4))
            self.assertEqual(menu_bar_size.height(), text_height + 2 * 6)

    def test_menu_separator_is_text_tint(self) -> None:
        # libadwaita's separator is its text at the border weight, so on a
        # dark menu it is lighter than the menu, on a light one darker.
        style = self.application.style()
        for name, surface, text in (("dark", QColor(54, 54, 58), QColor(255, 255, 255)), ("light", QColor(255, 255, 255), QColor(47, 47, 52))):
            with self.subTest(scheme=name):
                menu = QMenu()
                menu.ensurePolished()
                option = QStyleOptionMenuItem()
                option.initFrom(menu)
                option.menuItemType = QStyleOptionMenuItem.MenuItemType.Separator
                option.text = ""
                option.rect = QRect(0, 0, 120, 9)
                for role, color in ((QPalette.ColorRole.Window, surface), (QPalette.ColorRole.Button, surface), (QPalette.ColorRole.WindowText, text)):
                    option.palette.setColor(role, color)
                image = QImage(option.rect.size(), QImage.Format.Format_ARGB32)
                image.fill(surface)
                painter = QPainter(image)
                style.drawControl(QStyle.ControlElement.CE_MenuItem, option, painter, menu)
                painter.end()
                line = [image.pixelColor(60, y) for y in range(image.height())]
                drawn = [color for color in line if color != surface]
                self.assertTrue(drawn, "no separator drawn")
                if name == "dark":
                    self.assertTrue(all(color.lightness() > surface.lightness() for color in drawn), [c.name() for c in drawn])
                else:
                    self.assertTrue(all(color.lightness() < surface.lightness() for color in drawn), [c.name() for c in drawn])

    def test_progress_bar_matches_adwaita(self) -> None:
        # libadwaita's _progress-bar.scss: an 8 px trough, its progress filled
        # with the accent like a slider's.
        progress_bar = QProgressBar()
        progress_bar.resize(160, 24)
        progress_bar.setRange(0, 100)
        progress_bar.setValue(50)
        progress_bar.setTextVisible(False)
        progress_bar.ensurePolished()

        option = QStyleOptionProgressBar()
        option.initFrom(progress_bar)
        option.rect = QRect(progress_bar.rect())
        option.minimum = 0
        option.maximum = 100
        option.progress = 50
        option.textVisible = False
        option.state |= QStyle.StateFlag.State_Horizontal

        style = progress_bar.style()
        groove = style.subElementRect(
            QStyle.SubElement.SE_ProgressBarGroove, option, progress_bar
        )
        contents = style.subElementRect(
            QStyle.SubElement.SE_ProgressBarContents, option, progress_bar
        )
        size = style.sizeFromContents(
            QStyle.ContentsType.CT_ProgressBar,
            option,
            QSize(1, 1),
            progress_bar,
        )

        self.assertEqual(groove.height(), 8)
        self.assertEqual(contents.height(), 8)
        self.assertEqual(contents.width(), groove.width() // 2)
        self.assertEqual(size, QSize(8, 8))

        image = QImage(progress_bar.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(Qt.GlobalColor.transparent)
        painter = QPainter(image)
        filled = QStyleOptionProgressBar(option)
        filled.rect = contents
        style.drawControl(QStyle.ControlElement.CE_ProgressBarContents, filled, painter, progress_bar)
        painter.end()
        accent = option.palette.color(QPalette.ColorRole.Accent)
        self.assertEqual(image.pixelColor(contents.center()).rgba(), accent.rgba())

    def test_push_buttons_follow_adwaita_icon_setting(self) -> None:
        has_icons = bool(
            self.application.style().styleHint(
                QStyle.StyleHint.SH_DialogButtonBox_ButtonsHaveIcons
            )
        )
        self.assertTrue(has_icons)

    def test_dolphin_content_uses_view_surface(self) -> None:
        content = KItemListContainer()
        content.setFrameShape(QFrame.Shape.NoFrame)
        content.ensurePolished()

        self.assertEqual(content.viewport().backgroundRole(), QPalette.ColorRole.Base)
        self.assertEqual(content.viewport().foregroundRole(), QPalette.ColorRole.Text)

    def test_side_panel_polish_restores_owned_state(self) -> None:
        side_panel = KFilePlacesView()
        side_panel.setFrameShape(QFrame.Shape.Box)
        original_palette = QPalette(side_panel.palette())
        original_highlighted_text = QColor("#d04080")
        original_palette.setColor(
            QPalette.ColorRole.HighlightedText, original_highlighted_text
        )
        side_panel.setPalette(original_palette)
        original_font = side_panel.font()
        original_font.setBold(True)
        side_panel.setFont(original_font)
        side_panel.viewport().setBackgroundRole(QPalette.ColorRole.Window)
        side_panel.viewport().setAutoFillBackground(True)
        viewport_child = QWidget(side_panel.viewport())
        viewport_child.setBackgroundRole(QPalette.ColorRole.Window)
        viewport_child.setAutoFillBackground(True)
        side_panel.ensurePolished()

        self.assertEqual(side_panel.frameShape(), QFrame.Shape.NoFrame)

        side_panel.style().unpolish(side_panel)
        self.assertEqual(side_panel.frameShape(), QFrame.Shape.Box)
        self.assertEqual(
            side_panel.palette().color(QPalette.ColorRole.HighlightedText),
            original_highlighted_text,
        )
        self.assertTrue(side_panel.font().bold())
        self.assertTrue(side_panel.viewport().autoFillBackground())
        self.assertTrue(viewport_child.autoFillBackground())
        self.assertIsNone(side_panel.property("_kde_side_panel_view"))

    def test_side_panel_takes_the_configured_fill(self) -> None:
        side_panel = KFilePlacesView()
        side_panel.resize(160, 120)
        palette = side_panel.viewport().palette()
        palette.setColor(
            side_panel.viewport().backgroundRole(), Qt.GlobalColor.transparent
        )
        side_panel.viewport().setPalette(palette)
        side_panel.ensurePolished()

        fill = side_panel.grab().toImage().pixelColor(80, 100)

        self.assertEqual(fill, QColor(200, 210, 230))

    def test_dock_polish_restores_translucency_and_mask(self) -> None:
        dock = QDockWidget()
        original_mask = QRegion(QRect(1, 2, 30, 20))
        dock.setMask(original_mask)
        dock.ensurePolished()
        dock.show()
        self.application.processEvents()

        self.assertTrue(dock.testAttribute(Qt.WidgetAttribute.WA_TranslucentBackground))
        self.assertTrue(dock.mask().isEmpty())

        dock.style().unpolish(dock)
        self.assertFalse(
            dock.testAttribute(Qt.WidgetAttribute.WA_TranslucentBackground)
        )
        self.assertEqual(dock.mask(), original_mask)

    def test_compact_menu_selection_is_inset(self) -> None:
        if not self.is_compact:
            return

        menu = QMenu()
        palette = menu.palette()
        palette.setColor(QPalette.ColorRole.Base, QColor("#1d1d20"))
        palette.setColor(QPalette.ColorRole.Button, QColor("#36363a"))
        palette.setColor(QPalette.ColorRole.WindowText, QColor("#ffffff"))
        menu.setPalette(palette)
        menu.addAction("Before")
        selected_action = menu.addAction("Selected")
        menu.addAction("After")
        menu.setActiveAction(selected_action)
        menu.show()
        self.application.processEvents()

        selected_rect = menu.actionGeometry(selected_action)
        image = menu.grab().toImage()
        row_center = selected_rect.center().y()
        outer_color = image.pixelColor(selected_rect.left() + 2, row_center)
        selected_color = image.pixelColor(selected_rect.left() + 7, row_center)
        popover_color = menu.palette().color(QPalette.ColorRole.Button)

        self.assertEqual(outer_color, popover_color)
        self.assertNotEqual(selected_color, popover_color)

    def test_menu_selection_is_neutral_rounded(self) -> None:
        menu = QMenu()
        selected_action = menu.addAction("Selected")
        menu.setActiveAction(selected_action)
        menu.show()
        self.application.processEvents()

        selected_rect = menu.actionGeometry(selected_action)
        image = menu.grab().toImage()
        # The fill beside the label: the label's own pixels depend on the font.
        center = image.pixelColor(selected_rect.right() - 6, selected_rect.center().y())
        base = image.pixelColor(selected_rect.topLeft())
        rounded_edge = image.pixelColor(
            selected_rect.left() + 9, selected_rect.top() + 1
        )
        channel_spread = max(center.red(), center.green(), center.blue()) - min(
            center.red(), center.green(), center.blue()
        )

        self.assertLess(channel_spread, 5)
        self.assertNotEqual(center, base)
        self.assertNotEqual(rounded_edge, base)

    def test_toolbar_density_follows_compact_mode(self) -> None:
        style = self.application.style()
        tool_bar = QToolBar()
        tool_button = QToolButton(tool_bar)
        tool_button.setAutoRaise(True)
        tool_button.ensurePolished()
        tool_button_option = QStyleOptionToolButton()
        tool_button_option.initFrom(tool_button)
        tool_button_option.toolButtonStyle = Qt.ToolButtonStyle.ToolButtonIconOnly
        tool_button_size = style.sizeFromContents(
            QStyle.ContentsType.CT_ToolButton,
            tool_button_option,
            QSize(16, 16),
            tool_button,
        )
        tool_bar_metrics = (
            style.pixelMetric(QStyle.PixelMetric.PM_ToolBarItemMargin, None, tool_bar),
            style.pixelMetric(QStyle.PixelMetric.PM_ToolBarItemSpacing, None, tool_bar),
        )

        if self.is_compact:
            self.assertEqual(tool_button_size, QSize(36, 36))
            self.assertEqual(tool_bar_metrics, (0, 0))
        else:
            self.assertEqual(tool_button_size, QSize(32, 32))
            self.assertEqual(tool_bar_metrics, (1, 2))

    def test_round_toolbar_button_needs_request(self) -> None:
        def render_button(is_explicitly_round: bool) -> QImage:
            tool_bar = QToolBar()
            button = QToolButton(tool_bar)
            button.resize(34, 34)
            button.setAutoRaise(True)
            button.setProperty("_kde_round_button", is_explicitly_round)
            button.ensurePolished()

            option = QStyleOptionToolButton()
            option.initFrom(button)
            option.rect = QRect(button.rect())
            option.state |= QStyle.StateFlag.State_Enabled | QStyle.StateFlag.State_On
            option.palette.setColor(QPalette.ColorRole.Window, QColor("#ffffff"))
            option.palette.setColor(QPalette.ColorRole.Button, QColor("#ffffff"))
            option.palette.setColor(QPalette.ColorRole.ButtonText, QColor("#202020"))

            image = QImage(button.size(), QImage.Format.Format_ARGB32_Premultiplied)
            image.fill(QColor("#ffffff"))
            painter = QPainter(image)
            button.style().drawPrimitive(
                QStyle.PrimitiveElement.PE_PanelButtonTool,
                option,
                painter,
                button,
            )
            painter.end()
            return image

        rounded_rectangle = render_button(False)
        explicit_circle = render_button(True)
        self.assertLess(rounded_rectangle.pixelColor(8, 2).value(), 245)
        self.assertEqual(explicit_circle.pixelColor(8, 2), QColor("#ffffff"))
        if self.is_compact:
            self.assertLess(rounded_rectangle.pixelColor(5, 1).value(), 250)
        else:
            self.assertEqual(rounded_rectangle.pixelColor(5, 1), QColor("#ffffff"))

    def test_tab_padding_and_close_button(self) -> None:
        style = self.application.style()
        tab_option = QStyleOptionTab()
        tab_option.rect = QRect(10, 7, 120, 36)
        tab_option.shape = QTabBar.Shape.RoundedNorth
        tab_option.rightButtonSize = QSize(24, 24)

        horizontal_padding = style.pixelMetric(
            QStyle.PixelMetric.PM_TabBarTabHSpace, tab_option
        )
        close_rect = style.subElementRect(
            QStyle.SubElement.SE_TabBarTabRightButton, tab_option
        )

        self.assertEqual(horizontal_padding, 24)
        self.assertEqual(tab_option.rect.right() - close_rect.right(), 4)
        self.assertEqual(close_rect.center().y(), tab_option.rect.center().y())

        tab_bar = QTabBar()
        tab_text = "802.1x Security"
        tab_bar.setExpanding(False)
        tab_bar.addTab(tab_text)
        tab_bar.ensurePolished()
        tab_width = tab_bar.sizeHint().width()
        text_width = tab_bar.fontMetrics().horizontalAdvance(tab_text)
        self.assertGreaterEqual(tab_width - text_width, horizontal_padding)

    def test_field_is_well_under_depth(self) -> None:
        field = QLineEdit()
        field.resize(200, 34)
        field.ensurePolished()
        fill = field.grab().toImage().pixelColor(100, 17)
        has_depth = os.environ["EXPECTED_DEPTH"] == "1"

        self.assertEqual(fill.name() == QColor(40, 60, 80).name(), has_depth)

    def test_only_the_current_tab_is_filled(self) -> None:
        tab_bar = QTabBar()
        tab_bar.setExpanding(False)
        tab_bar.addTab("Current")
        tab_bar.addTab("Other")
        tab_bar.resize(tab_bar.sizeHint())
        tab_bar.ensurePolished()
        image = tab_bar.grab().toImage()
        strip = tab_bar.palette().color(QPalette.ColorRole.Window)

        def fill(index: int) -> QColor:
            rect = tab_bar.tabRect(index)
            return image.pixelColor(rect.left() + 6, rect.center().y())

        self.assertEqual(fill(1).name(), strip.name())
        self.assertNotEqual(fill(0).name(), strip.name())

    def assert_sidebar_selection_contract(
        self,
        side_panel: QListView,
        option: QStyleOptionViewItem,
        item_size: QSize,
        state_colors: tuple[QColor, QColor, QColor, QColor],
    ) -> None:
        selected, selected_hover, selected_pressed, hover = state_colors
        for color in state_colors:
            channel_spread = max(color.red(), color.green(), color.blue()) - min(
                color.red(), color.green(), color.blue()
            )
            self.assertLess(channel_spread, 5)

        expected_height = 28 if self.is_compact else 32
        expected_selected = QColor("#e4e4e4") if self.is_compact else QColor("#e8e8e8")
        self.assertEqual(item_size.height(), expected_height)
        self.assertEqual(selected, expected_selected)
        selected_image = rendered_item_view_image(
            side_panel, option, QStyle.StateFlag.State_Selected
        )
        center_y = option.rect.center().y()
        self.assertNotEqual(
            selected_image.pixelColor(option.rect.left(), center_y), QColor("#ffffff")
        )
        self.assertNotEqual(
            selected_image.pixelColor(selected_image.width() - 1, center_y),
            QColor("#ffffff"),
        )
        self.assertNotEqual(
            selected_image.pixelColor(option.rect.center().x(), 1), QColor("#ffffff")
        )
        if self.is_compact:
            self.assertEqual(
                selected_image.pixelColor(option.rect.left(), option.rect.top()),
                QColor("#ffffff"),
            )
            self.assertNotEqual(
                selected_image.pixelColor(option.rect.center().x(), option.rect.top()),
                QColor("#ffffff"),
            )
        self.assertGreater(hover.value(), selected.value())
        self.assertGreater(selected.value(), selected_hover.value())
        self.assertGreater(selected_hover.value(), selected_pressed.value())
        self.assertEqual(
            side_panel.palette().color(
                QPalette.ColorGroup.Inactive, QPalette.ColorRole.HighlightedText
            ),
            side_panel.palette().color(
                QPalette.ColorGroup.Active, QPalette.ColorRole.WindowText
            ),
        )

    @staticmethod
    def side_panel_fixture() -> tuple[QListView, QStyleOptionViewItem]:
        side_panel = KFilePlacesView()
        side_panel.setViewMode(QListView.ViewMode.ListMode)
        side_panel.resize(180, 40)
        side_panel.ensurePolished()
        side_panel.viewport().resize(179, 40)

        option = QStyleOptionViewItem()
        option.initFrom(side_panel)
        option.rect = QRect(0, 0, 176, 38)
        option.palette.setColor(QPalette.ColorRole.Base, QColor("#ffffff"))
        option.palette.setColor(QPalette.ColorRole.Text, QColor("#808080"))
        option.palette.setColor(QPalette.ColorRole.WindowText, QColor("#202020"))
        option.palette.setColor(
            QPalette.ColorGroup.Inactive,
            QPalette.ColorRole.WindowText,
            QColor("#808080"),
        )
        option.palette.setColor(QPalette.ColorRole.Highlight, QColor("#3584e4"))
        option.palette.setColor(QPalette.ColorRole.Accent, QColor("#3584e4"))
        option.palette.setColor(QPalette.ColorRole.Link, QColor("#1b6acb"))
        return side_panel, option

    def test_side_panel_selection_is_neutral(self) -> None:
        if self.current_tint:
            return
        side_panel, option = self.side_panel_fixture()

        item_size = side_panel.style().sizeFromContents(
            QStyle.ContentsType.CT_ItemViewItem,
            option,
            QSize(120, 20),
            side_panel,
        )
        if self.is_compact:
            option.rect.setHeight(item_size.height())

        selected = rendered_item_view_center(
            side_panel, option, QStyle.StateFlag.State_Selected
        )
        selected_hover = rendered_item_view_center(
            side_panel,
            option,
            QStyle.StateFlag.State_Selected | QStyle.StateFlag.State_MouseOver,
        )
        selected_pressed = rendered_item_view_center(
            side_panel,
            option,
            QStyle.StateFlag.State_Selected
            | QStyle.StateFlag.State_MouseOver
            | QStyle.StateFlag.State_Sunken,
        )
        hover = rendered_item_view_center(
            side_panel, option, QStyle.StateFlag.State_MouseOver
        )
        self.assert_sidebar_selection_contract(
            side_panel,
            option,
            item_size,
            (selected, selected_hover, selected_pressed, hover),
        )

    def test_current_side_panel_row_accented(self) -> None:
        """BigStyle's tint over the pane, and an accent bar on the leading edge."""
        if not self.current_tint:
            return
        side_panel, option = self.side_panel_fixture()
        alpha = self.current_tint / 100
        accent = QColor("#3584e4")
        expected = QColor(
            *(
                round(channel * alpha + 255 * (1 - alpha))
                for channel in (accent.red(), accent.green(), accent.blue())
            )
        )
        center_y = option.rect.center().y()

        image = rendered_item_view_image(
            side_panel, option, QStyle.StateFlag.State_Selected
        )
        self.assertLess(
            color_distance(image.pixelColor(option.rect.center()), expected), 3
        )
        self.assertEqual(image.pixelColor(0, center_y), QColor("#1b6acb"))
        self.assertNotEqual(
            image.pixelColor(image.width() - 1, center_y), QColor("#1b6acb")
        )

        option.direction = Qt.LayoutDirection.RightToLeft
        mirrored = rendered_item_view_image(
            side_panel, option, QStyle.StateFlag.State_Selected
        )
        self.assertEqual(
            mirrored.pixelColor(mirrored.width() - 1, center_y), QColor("#1b6acb")
        )
        self.assertNotEqual(mirrored.pixelColor(0, center_y), QColor("#1b6acb"))


if __name__ == "__main__":
    unittest.main()
