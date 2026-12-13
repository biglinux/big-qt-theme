# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Regression checks for selected rows of Qt Quick item delegates."""

from __future__ import annotations

import unittest

from PyQt6.QtCore import QRect, Qt
from PyQt6.QtGui import QColor, QImage, QPainter, QPalette
from PyQt6.QtQuick import QQuickItem
from PyQt6.QtWidgets import QStyle, QStyleOptionViewItem
from style_under_test import big_application


class QuickSelectionTest(unittest.TestCase):
    """A Qt Quick delegate labels its selected row in the selection text color,
    white in most schemes, so the row needs a fill that color reads on: a full
    accent on a light plane, GTK's neutral sidebar row on a dark one."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()

    def _selected_row_color(self, style_object: QQuickItem | None, palette: QPalette | None = None) -> QColor:
        option = QStyleOptionViewItem()
        option.rect = QRect(0, 0, 160, 36)
        option.palette = palette or self.application.palette()
        option.state = (
            QStyle.StateFlag.State_Enabled
            | QStyle.StateFlag.State_Active
            | QStyle.StateFlag.State_Selected
        )
        option.styleObject = style_object
        image = QImage(option.rect.size(), QImage.Format.Format_ARGB32)
        image.fill(Qt.GlobalColor.transparent)
        painter = QPainter(image)
        self.application.style().drawPrimitive(
            QStyle.PrimitiveElement.PE_PanelItemViewItem, option, painter, None
        )
        painter.end()
        return image.pixelColor(80, 18)

    def test_quick_row_takes_full_accent(self) -> None:
        item = QQuickItem()
        color = self._selected_row_color(item)
        accent = self.application.palette().color(QPalette.ColorGroup.Active, QPalette.ColorRole.Accent)
        self.assertEqual(color.alpha(), 255, "the selected Qt Quick row is translucent")
        self.assertEqual(color.rgb(), accent.rgb())

    def test_quick_row_on_dark_plane_is_neutral(self) -> None:
        palette = QPalette(self.application.palette())
        palette.setColor(QPalette.ColorRole.Window, QColor(29, 29, 32))
        palette.setColor(QPalette.ColorRole.WindowText, QColor(255, 255, 255))
        color = self._selected_row_color(QQuickItem(), palette)
        self.assertLess(color.alpha(), 255, "the row is not an overlay on its plane")
        self.assertEqual((color.red(), color.green(), color.blue()), (255, 255, 255), "the row is not the plane's text")

    def test_widget_row_keeps_its_tint(self) -> None:
        self.assertLess(self._selected_row_color(None).alpha(), 255)


if __name__ == "__main__":
    unittest.main()
