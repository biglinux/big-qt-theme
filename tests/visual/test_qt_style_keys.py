# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""What the style's keys, its item view cache and dialog bands change."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

from PyQt6.QtCore import QMetaObject, QRect, QSize, QStringListModel, Qt
from PyQt6.QtGui import QColor, QImage, QPainter, QPalette
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import (
    QApplication,
    QDialog,
    QLabel,
    QListView,
    QStyle,
    QStyleOptionSlider,
    QStyleOptionViewItem,
    QToolBar,
    QVBoxLayout,
)
from style_under_test import big_application

CONFIG_HOME = Path(os.environ["XDG_CONFIG_HOME"])
STYLE_CONFIG = CONFIG_HOME / "big-qt-themerc"

# Adwaita's row heights (breezemetrics.h): a plain row, and a sidebar's.
ITEM_VIEW_HEIGHT = 34
SIDEBAR_ITEM_HEIGHT = 38


def prepare_settings() -> str:
    """Give the tools area a header color of its own."""
    kdeglobals = CONFIG_HOME / "kdeglobals"
    kdeglobals.write_text(
        kdeglobals.read_text(encoding="utf-8")
        + "[Colors:Header]\nBackgroundNormal=200,210,230\n",
        encoding="utf-8",
    )
    return STYLE_CONFIG.read_text(encoding="utf-8")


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


def item_height(view: QListView) -> int:
    option = QStyleOptionViewItem()
    option.initFrom(view)
    option.rect = QRect(0, 0, view.viewport().width(), 20)
    size = view.style().sizeFromContents(
        QStyle.ContentsType.CT_ItemViewItem, option, QSize(10, 10), view
    )
    return size.height()


def shown_list_view(test: unittest.TestCase, model: QStringListModel) -> QListView:
    view = QListView()
    view.setModel(model)
    view.resize(200, 200)
    view.show()
    test.assertTrue(QTest.qWaitForWindowExposed(view))
    test.addCleanup(view.close)
    return view


class StyleKeysTest(unittest.TestCase):
    """Settings keys reach what they name."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.stock_settings = prepare_settings()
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

    def test_item_view_property_connects_once(self) -> None:
        model = QStringListModel(["Display"])
        view = shown_list_view(self, model)
        item_height(view)
        connections = view.receivers(view.destroyed)

        for value in range(20):
            view.setProperty("_styleKeysProbe", value)
            item_height(view)

        self.assertEqual(view.receivers(view.destroyed), connections)
        view.setProperty("_kde_side_panel_view", True)
        self.assertEqual(item_height(view), SIDEBAR_ITEM_HEIGHT)

    def test_list_view_mode_change_reaches_rows(self) -> None:
        model = QStringListModel(["Display"])
        view = shown_list_view(self, model)

        heights = [item_height(view)]
        view.setViewMode(QListView.ViewMode.IconMode)
        heights.append(item_height(view))
        view.setViewMode(QListView.ViewMode.ListMode)
        heights.append(item_height(view))

        self.assertEqual(
            heights, [ITEM_VIEW_HEIGHT, SIDEBAR_ITEM_HEIGHT, ITEM_VIEW_HEIGHT]
        )

    def test_dialog_band_skips_hidden_toolbar(self) -> None:
        def top_and_window(toolbar_shown: bool) -> tuple[QColor, QColor]:
            dialog = QDialog()
            layout = QVBoxLayout(dialog)
            toolbar = QToolBar()
            toolbar.addAction("Open")
            layout.addWidget(toolbar)
            layout.addWidget(QLabel("Body"))
            toolbar.setVisible(toolbar_shown)
            dialog.resize(240, 160)
            dialog.show()
            self.assertTrue(QTest.qWaitForWindowExposed(dialog))
            image = dialog.grab().toImage()
            dialog.close()
            return (
                image.pixelColor(image.width() // 2, 1),
                dialog.palette().color(QPalette.ColorRole.Window),
            )

        top, window = top_and_window(True)
        self.assertNotEqual(top.name(), window.name())
        top, window = top_and_window(False)
        self.assertEqual(top.name(), window.name())


if __name__ == "__main__":
    unittest.main()
