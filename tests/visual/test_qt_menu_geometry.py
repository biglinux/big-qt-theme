# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Regression checks for menu label and shortcut geometry."""

from __future__ import annotations

import unittest

from PyQt6.QtCore import QRect, Qt
from PyQt6.QtGui import QColor, QFontMetrics, QPalette
from PyQt6.QtWidgets import (
    QApplication,
    QLineEdit,
    QMenu,
    QStyle,
    QStyleOptionMenuItem,
    QWidget,
)


class MenuGeometryTest(unittest.TestCase):
    """Verify the QMenu shortcut-column contract the style uses."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = QApplication.instance() or QApplication([])

    def test_reserved_shortcut_width_does_not_shrink_intrinsic_item_width(
        self,
    ) -> None:
        menu = QMenu()
        menu.ensurePolished()
        style = menu.style()
        self.assertEqual(style.objectName().lower(), "big")
        self.assertEqual(
            style.pixelMetric(QStyle.PixelMetric.PM_MenuHMargin, None, menu),
            6,
            "test requires the regular Adwaita density",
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
