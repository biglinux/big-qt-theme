# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Regression checks for menu label and shortcut geometry."""

from __future__ import annotations

import itertools
import unittest

from color_metrics import contrast_ratio
from PyQt6.QtCore import QPoint, QRect, Qt
from PyQt6.QtGui import QColor, QFontMetrics, QIcon, QImage, QPainter, QPalette, QPixmap
from PyQt6.QtWidgets import (
    QLineEdit,
    QMenu,
    QStyle,
    QStyleOption,
    QStyleOptionMenuItem,
    QWidget,
)
from style_under_test import big_application


class MenuGeometryTest(unittest.TestCase):
    """Verify the QMenu shortcut-column contract the style uses."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()

    def test_shortcut_column_keeps_item_width(
        self,
    ) -> None:
        menu = QMenu()
        menu.ensurePolished()
        style = menu.style()
        self.assertEqual(
            style.pixelMetric(QStyle.PixelMetric.PM_MenuHMargin, None, menu),
            4,
            "test requires the regular density",
        )

        label = "Mover para a Lixeira…"
        option = QStyleOptionMenuItem()
        option.initFrom(menu)
        option.font = menu.font()
        option.fontMetrics = QFontMetrics(option.font)
        option.text = f"{label}\tCtrl+Shift+T"
        option.menuItemType = QStyleOptionMenuItem.MenuItemType.Normal
        option.menuHasCheckableItems = False
        option.maxIconWidth = 20
        contents_size = option.fontMetrics.boundingRect(
            QRect(),
            Qt.TextFlag.TextSingleLine | Qt.TextFlag.TextShowMnemonic,
            label,
        ).size()

        option.reservedShortcutWidth = 0
        without_reserved_shortcut = style.sizeFromContents(
            QStyle.ContentsType.CT_MenuItem, option, contents_size, menu
        )
        option.reservedShortcutWidth = 70
        with_reserved_shortcut = style.sizeFromContents(
            QStyle.ContentsType.CT_MenuItem, option, contents_size, menu
        )

        self.assertEqual(
            with_reserved_shortcut.width(),
            without_reserved_shortcut.width(),
            "QMenu adds the widest shortcut column after CT_MenuItem sizing",
        )

    def _icon_columns(
        self,
        *,
        checkable_menu: bool,
        checked: bool,
        check_type: QStyleOptionMenuItem.CheckType = QStyleOptionMenuItem.CheckType.NonExclusive,
    ) -> list[int]:
        """The x of every column the item's two-color icon paints."""
        menu = QMenu()
        menu.ensurePolished()
        style = menu.style()
        pixmap = QPixmap(16, 16)
        pixmap.fill(QColor("#ff0000"))
        painter = QPainter(pixmap)
        painter.fillRect(0, 8, 16, 8, QColor("#00ff00"))
        painter.end()

        option = QStyleOptionMenuItem()
        option.initFrom(menu)
        option.font = menu.font()
        option.fontMetrics = QFontMetrics(option.font)
        option.text = "Locais"
        option.icon = QIcon(pixmap)
        option.menuItemType = QStyleOptionMenuItem.MenuItemType.Normal
        option.menuHasCheckableItems = checkable_menu
        option.checkType = (
            check_type if checkable_menu else QStyleOptionMenuItem.CheckType.NotCheckable
        )
        option.checked = checked
        # QMenu reserves the small icon size plus 4 px.
        option.maxIconWidth = style.pixelMetric(QStyle.PixelMetric.PM_SmallIconSize, None, menu) + 4
        size = style.sizeFromContents(
            QStyle.ContentsType.CT_MenuItem,
            option,
            option.fontMetrics.size(Qt.TextFlag.TextSingleLine, option.text),
            menu,
        )
        option.rect = QRect(QPoint(), size)
        image = QImage(size, QImage.Format.Format_ARGB32)
        image.fill(Qt.GlobalColor.transparent)
        painter = QPainter(image)
        style.drawControl(QStyle.ControlElement.CE_MenuItem, option, painter, menu)
        painter.end()

        def icon_pixel(color: QColor) -> bool:
            return color.alpha() > 200 and abs(color.red() - color.green()) > 200 and color.blue() < 60

        return [
            x
            for x in range(size.width())
            if any(icon_pixel(image.pixelColor(x, y)) for y in range(size.height()))
        ]

    def test_shortcut_reads_at_text_contrast(self) -> None:
        # A shortcut is dimmed beside its label, but it is text: 4.5:1.
        for (background, text), selected in itertools.product(
            (("#fafafb", "#1f1f1f"), ("#3a3a3a", "#ffffff")), (False, True)
        ):
            with self.subTest(background=background, selected=selected):
                menu = QMenu()
                menu.ensurePolished()
                option = QStyleOptionMenuItem()
                option.initFrom(menu)
                option.palette.setColor(QPalette.ColorRole.Button, QColor(background))
                option.palette.setColor(QPalette.ColorRole.Window, QColor(background))
                option.palette.setColor(QPalette.ColorRole.WindowText, QColor(text))
                option.rect = QRect(0, 0, 240, 28)
                option.text = "Open\tCtrl+O"
                option.menuItemType = QStyleOptionMenuItem.MenuItemType.Normal
                option.state |= QStyle.StateFlag.State_Enabled
                if selected:
                    option.state |= QStyle.StateFlag.State_Selected
                image = QImage(240, 28, QImage.Format.Format_ARGB32_Premultiplied)
                image.fill(QColor(background))
                painter = QPainter(image)
                menu.style().drawControl(
                    QStyle.ControlElement.CE_MenuItem, option, painter, menu
                )
                painter.end()
                # The row as painted, highlighted or not, between label and shortcut.
                row = image.pixelColor(130, 14)
                shortcut = max(
                    (
                        image.pixelColor(x, y)
                        for y in range(28)
                        for x in range(150, 240)
                    ),
                    key=lambda pixel: contrast_ratio(pixel, row),
                )
                self.assertGreaterEqual(
                    contrast_ratio(shortcut, row), 4.5, shortcut.name()
                )

    def test_dark_menu_edge_shows_against_the_window(self) -> None:
        # A dark line disappears against a dark window; dark menus take a faint
        # light edge instead, lighter than their surface.
        menu = QMenu()
        menu.ensurePolished()
        option = QStyleOption()
        option.initFrom(menu)
        for role, color in (
            (QPalette.ColorRole.Button, "#3a3a3a"),
            (QPalette.ColorRole.Window, "#2e2e32"),
            (QPalette.ColorRole.WindowText, "#ffffff"),
        ):
            option.palette.setColor(role, QColor(color))
        option.rect = QRect(0, 0, 120, 80)
        image = QImage(120, 80, QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(QColor("#2e2e32"))
        painter = QPainter(image)
        menu.style().drawPrimitive(
            QStyle.PrimitiveElement.PE_PanelMenu, option, painter, None
        )
        painter.end()
        surface = image.pixelColor(60, 40)
        edge = max(
            (image.pixelColor(x, 40) for x in range(0, 6)), key=QColor.lightness
        )
        self.assertGreater(edge.lightness(), surface.lightness(), edge.name())

    def test_check_column_keeps_icon_position(self) -> None:
        plain = self._icon_columns(checkable_menu=False, checked=False)
        beside_checks = self._icon_columns(checkable_menu=True, checked=False)
        self.assertTrue(plain, "the icon was not drawn")
        self.assertEqual(
            beside_checks,
            plain,
            "an icon in a menu with checkable items leaves its column",
        )

    def test_unchecked_radio_item_keeps_icon(self) -> None:
        self.assertEqual(
            self._icon_columns(
                checkable_menu=True,
                checked=False,
                check_type=QStyleOptionMenuItem.CheckType.Exclusive,
            ),
            self._icon_columns(checkable_menu=False, checked=False),
            "an unchecked radio item hides its icon",
        )

    def test_checked_item_shows_check_alone(self) -> None:
        self.assertEqual(
            self._icon_columns(checkable_menu=True, checked=True),
            [],
            "a checked item draws its icon under the check",
        )

    def test_entry_palette_follows_application_palette_changes(self) -> None:
        original_application_palette = QPalette(self.application.palette())
        self.addCleanup(self.application.setPalette, original_application_palette)
        parent = QWidget()
        entry = QLineEdit(parent)
        parent.show()
        self.application.processEvents()
        light_background = entry.palette().color(QPalette.ColorRole.Base)

        dark_palette = self.application.palette()
        for role, color in (
            (QPalette.ColorRole.Window, "#202020"),
            (QPalette.ColorRole.WindowText, "#f0f0f0"),
            (QPalette.ColorRole.Base, "#181818"),
            (QPalette.ColorRole.Text, "#f0f0f0"),
            (QPalette.ColorRole.Button, "#303030"),
            (QPalette.ColorRole.ButtonText, "#f0f0f0"),
        ):
            dark_palette.setColor(role, QColor(color))
        self.application.setPalette(dark_palette)
        # The style refreshes explicit entry palettes on the event-loop turn after
        # Qt finishes propagating ApplicationPaletteChange.
        self.application.processEvents()
        self.application.processEvents()

        dark_background = entry.palette().color(QPalette.ColorRole.Base)
        self.assertNotEqual(dark_background, light_background)
        self.assertLess(dark_background.lightness(), 128)


if __name__ == "__main__":
    unittest.main()
