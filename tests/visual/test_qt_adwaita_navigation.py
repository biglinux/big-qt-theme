# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Regression checks for Dolphin navigation controls, completion popups and the wheel."""

from __future__ import annotations

import os
import unittest

from PyQt6.QtCore import QT_VERSION, QPoint, QPointF, QRect, QSize, Qt
from PyQt6.QtGui import QColor, QImage, QPainter, QPalette, QWheelEvent
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import (
    QApplication,
    QComboBox,
    QFrame,
    QLineEdit,
    QListWidget,
    QMenu,
    QStyle,
    QStyleOptionFrame,
    QStyleOptionToolButton,
    QStyleOptionViewItem,
    QTabBar,
    QToolBar,
    QToolButton,
    QWidget,
)
from style_under_test import big_application


class KUrlNavigator(QWidget):
    """Expose the KDE runtime class name used by the style contract."""


class KCompletionBox(QListWidget):
    """Expose the KDE runtime class name used by the style contract."""


class KUrlNavigatorToggleButton(QToolButton):
    """Expose the KDE runtime class suffix used by the toggle-arrow contract."""


class StatusBarSpaceInfo(QWidget):
    """Expose Dolphin's free-space container class used by the style contract."""


def darkest_pixel_value(image: QImage, rect: QRect) -> int:
    return min(
        (
            image.pixelColor(x, y).value()
            for y in range(rect.top(), rect.bottom() + 1)
            for x in range(rect.left(), rect.right() + 1)
        ),
        default=255,
    )


def dark_pixel_bounds(image: QImage) -> QRect:
    points = [
        (x, y)
        for y in range(image.height())
        for x in range(image.width())
        if image.pixelColor(x, y).value() < 100
    ]
    if not points:
        return QRect()
    xs, ys = zip(*points, strict=True)
    return QRect(min(xs), min(ys), max(xs) - min(xs) + 1, max(ys) - min(ys) + 1)


def rendered_down_arrow_bounds(button: QToolButton) -> QRect:
    button.resize(34, 34)
    button.ensurePolished()
    option = QStyleOptionToolButton()
    option.initFrom(button)
    option.rect = QRect(button.rect())
    option.features = QStyleOptionToolButton.ToolButtonFeature.Arrow
    option.arrowType = Qt.ArrowType.DownArrow
    option.palette.setColor(QPalette.ColorRole.ButtonText, QColor("#000000"))
    image = QImage(button.size(), QImage.Format.Format_ARGB32_Premultiplied)
    image.fill(QColor("#ffffff"))
    painter = QPainter(image)
    button.style().drawPrimitive(
        QStyle.PrimitiveElement.PE_IndicatorArrowDown, option, painter, button
    )
    painter.end()
    return dark_pixel_bounds(image)


def scroll_wheel_down(widget: QWidget) -> None:
    center = QPointF(widget.rect().center())
    event = QWheelEvent(
        center,
        QPointF(widget.mapToGlobal(center)),
        QPoint(),
        QPoint(0, -120),
        Qt.MouseButton.NoButton,
        Qt.KeyboardModifier.NoModifier,
        Qt.ScrollPhase.NoScrollPhase,
        False,
    )
    QApplication.sendEvent(widget, event)


class AdwaitaNavigationTest(unittest.TestCase):
    """Verify Adwaita navigation widgets."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.is_compact = os.environ["EXPECTED_COMPACT"] == "1"
        cls.has_depth = os.environ["EXPECTED_DEPTH"] == "1"

    def test_wheel_leaves_choice_alone(self) -> None:
        # libadwaita's dropdowns and tab bars ignore the wheel.
        combo_box = QComboBox()
        combo_box.addItems(["One", "Two", "Three"])
        tab_bar = QTabBar()
        for title in ("One", "Two", "Three"):
            tab_bar.addTab(title)
        for widget in (combo_box, tab_bar):
            with self.subTest(widget=type(widget).__name__):
                widget.resize(200, 40)
                widget.show()
                scroll_wheel_down(widget)
                self.assertEqual(widget.currentIndex(), 0)
                widget.close()

    @unittest.skipIf(QT_VERSION < 0x060C00, "Qt asks for the icons from 6.12")
    def test_tab_scroll_buttons_show_symbolic_icons(self) -> None:
        shapes = {
            QTabBar.Shape.RoundedNorth: ["go-next-symbolic", "go-previous-symbolic"],
            QTabBar.Shape.RoundedWest: ["go-down-symbolic", "go-up-symbolic"],
        }
        for shape, icons in shapes.items():
            with self.subTest(shape=shape):
                tab_bar = QTabBar()
                tab_bar.setShape(shape)
                for index in range(20):
                    tab_bar.addTab(f"Tab {index}")
                tab_bar.resize(120, 120)
                tab_bar.show()
                self.assertTrue(QTest.qWaitForWindowExposed(tab_bar))
                buttons = tab_bar.findChildren(QToolButton)
                self.assertEqual(
                    sorted(button.icon().name() for button in buttons), icons
                )
                tab_bar.close()

    def test_dolphin_space_menu_fits_status_bar(self) -> None:
        space_info = StatusBarSpaceInfo()
        self.assertTrue(space_info.inherits("StatusBarSpaceInfo"))
        button = QToolButton(space_info)
        button.setAutoRaise(True)
        button.setText("38.9 GiB Free")
        button.setMenu(QMenu(button))
        button.setPopupMode(QToolButton.ToolButtonPopupMode.InstantPopup)
        button.resize(120, 24)
        button.ensurePolished()

        option = QStyleOptionToolButton()
        option.initFrom(button)
        option.rect = QRect(button.rect())
        option.state |= QStyle.StateFlag.State_AutoRaise
        option.state &= ~QStyle.StateFlag.State_MouseOver
        option.features = QStyleOptionToolButton.ToolButtonFeature.HasMenu
        option.toolButtonStyle = Qt.ToolButtonStyle.ToolButtonTextOnly
        option.text = button.text()

        untouched = QColor("#ff00ff")
        idle_image = QImage(button.size(), QImage.Format.Format_ARGB32_Premultiplied)
        idle_image.fill(untouched)
        painter = QPainter(idle_image)
        button.style().drawPrimitive(
            QStyle.PrimitiveElement.PE_PanelButtonTool, option, painter, button
        )
        painter.end()
        self.assertTrue(
            all(
                idle_image.pixelColor(x, y) == untouched
                for y in range(idle_image.height())
                for x in range(idle_image.width())
            )
        )

        size = button.style().sizeFromContents(
            QStyle.ContentsType.CT_ToolButton,
            option,
            QSize(option.fontMetrics.horizontalAdvance(option.text), 16),
            button,
        )
        if self.has_depth:
            self.assertLess(size.height(), 38)
        self.assertGreater(
            size.width(), option.fontMetrics.horizontalAdvance(option.text)
        )

    def test_delayed_tool_button_arrow_is_horizontal(self) -> None:
        toolbar = QToolBar()
        button = QToolButton(toolbar)
        extent = 36 if self.is_compact else 34
        button.resize(extent, extent)
        button.setIcon(button.style().standardIcon(QStyle.StandardPixmap.SP_ArrowBack))
        button.setIconSize(button.iconSize())
        button.setMenu(QMenu(button))
        button.setPopupMode(QToolButton.ToolButtonPopupMode.DelayedPopup)
        button.ensurePolished()

        option = QStyleOptionToolButton()
        option.initFrom(button)
        option.rect = QRect(button.rect())
        option.features = (
            QStyleOptionToolButton.ToolButtonFeature.HasMenu
            | QStyleOptionToolButton.ToolButtonFeature.PopupDelay
        )
        option.icon = button.icon()
        option.iconSize = button.iconSize()
        option.toolButtonStyle = Qt.ToolButtonStyle.ToolButtonIconOnly

        menu_rect = button.style().subControlRect(
            QStyle.ComplexControl.CC_ToolButton,
            option,
            QStyle.SubControl.SC_ToolButtonMenu,
            button,
        )
        button_rect = button.style().subControlRect(
            QStyle.ComplexControl.CC_ToolButton,
            option,
            QStyle.SubControl.SC_ToolButton,
            button,
        )
        self.assertLessEqual(
            abs(menu_rect.center().y() - button.rect().center().y()), 1
        )
        self.assertGreater(menu_rect.center().x(), button.rect().center().x())
        self.assertLess(button_rect.right(), menu_rect.left())
        expected_end_padding = 6 if self.is_compact else 4
        self.assertEqual(
            button.rect().right() - menu_rect.right(), expected_end_padding
        )
        self.assertEqual(menu_rect.width(), 4)

        option.palette.setColor(QPalette.ColorRole.ButtonText, QColor("#000000"))
        image = QImage(button.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(QColor("#ffffff"))
        painter = QPainter(image)
        button.style().drawComplexControl(
            QStyle.ComplexControl.CC_ToolButton, option, painter, button
        )
        painter.end()
        darkest_arrow_pixel = darkest_pixel_value(image, menu_rect)
        self.assertGreater(darkest_arrow_pixel, 70)
        self.assertLess(darkest_arrow_pixel, 220)

    def test_compact_toolbar_button_has_comfortable_extent(self) -> None:
        if not self.is_compact:
            return

        toolbar = QToolBar()
        button = QToolButton(toolbar)
        button.setIcon(button.style().standardIcon(QStyle.StandardPixmap.SP_ArrowBack))
        button.ensurePolished()

        option = QStyleOptionToolButton()
        option.initFrom(button)
        option.icon = button.icon()
        option.iconSize = button.iconSize()
        option.toolButtonStyle = Qt.ToolButtonStyle.ToolButtonIconOnly

        size = button.style().sizeFromContents(
            QStyle.ContentsType.CT_ToolButton,
            option,
            QSize(16, 16),
            button,
        )

        self.assertGreaterEqual(size.width(), 36)
        self.assertEqual(size.height(), 36)

    def test_url_navigator_is_one_field_in_both_modes(self) -> None:
        # As GTK's path bar, the location sits in one rounded field, whether
        # it shows the path's buttons or the editor.
        navigator = KUrlNavigator()
        self.assertTrue(navigator.inherits("KUrlNavigator"))
        navigator.resize(180, 34)
        navigator.ensurePolished()

        option = QStyleOptionFrame()
        option.initFrom(navigator)
        option.rect = QRect(navigator.rect())
        option.lineWidth = 1
        option.state |= QStyle.StateFlag.State_Sunken

        untouched = QColor("#ff00ff")

        def field_center() -> QColor:
            image = QImage(navigator.size(), QImage.Format.Format_ARGB32_Premultiplied)
            image.fill(untouched)
            painter = QPainter(image)
            navigator.style().drawPrimitive(
                QStyle.PrimitiveElement.PE_FrameLineEdit, option, painter, navigator
            )
            painter.end()
            return image.pixelColor(image.rect().center())

        breadcrumbs = field_center()
        editor = QLineEdit(navigator)
        editor.show()
        editing = field_center()

        self.assertNotEqual(breadcrumbs, untouched)
        self.assertEqual(breadcrumbs, editing)

    def test_url_navigator_wears_its_field_with_the_background_off(self) -> None:
        # Dolphin turns KUrlNavigator's own background off in its toolbar, so
        # the style lays the field under the path's buttons itself.
        window = QWidget()
        window.setAutoFillBackground(True)
        navigator = KUrlNavigator(window)
        navigator.setGeometry(10, 10, 180, 32)
        window.resize(200, 52)
        window.show()
        self.assertTrue(QTest.qWaitForWindowExposed(window))
        image = window.grab().toImage()
        backdrop = image.pixelColor(2, 2)
        field = image.pixelColor(100, 26)
        self.assertNotEqual(field, backdrop, field.name())

        editor = QLineEdit(navigator)
        editor.setFrame(False)
        editor.setGeometry(navigator.rect())
        editor.setStyleSheet("background: transparent")
        editor.show()
        QTest.qWait(20)
        image = window.grab().toImage()
        self.assertEqual(image.pixelColor(100, 26), backdrop)

    def test_dolphin_status_bar_continues_the_view(self) -> None:
        # Dolphin's status bar sits at the foot of the file view: it takes the
        # view's plane, as libadwaita keeps a content column in one tone.
        class DolphinStatusBar(QWidget):
            pass

        status = DolphinStatusBar()
        status.ensurePolished()
        self.assertTrue(status.autoFillBackground())
        self.assertEqual(status.backgroundRole(), QPalette.ColorRole.Base)

    def test_completion_popup_selection_is_neutral(self) -> None:
        completion = KCompletionBox()
        self.assertTrue(completion.inherits("KCompletionBox"))
        completion.addItems(["/home/user/projects/", "/home/user/archive/"])
        completion.resize(320, 80)
        completion.ensurePolished()

        option = QStyleOptionViewItem()
        option.initFrom(completion)
        option.rect = QRect(0, 0, 300, 34)
        option.state |= QStyle.StateFlag.State_Selected
        option.palette.setColor(QPalette.ColorRole.Base, QColor("#ffffff"))
        option.palette.setColor(QPalette.ColorRole.Text, QColor("#202020"))
        option.palette.setColor(QPalette.ColorRole.Highlight, QColor("#3584e4"))
        option.palette.setColor(QPalette.ColorRole.Accent, QColor("#3584e4"))

        image = QImage(option.rect.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(QColor("#ffffff"))
        painter = QPainter(image)
        completion.style().drawPrimitive(
            QStyle.PrimitiveElement.PE_PanelItemViewItem,
            option,
            painter,
            completion,
        )
        painter.end()

        selection = image.pixelColor(option.rect.center())
        is_neutral = (
            max(selection.red(), selection.green(), selection.blue())
            - min(selection.red(), selection.green(), selection.blue())
            < 5
        )
        self.assertTrue(is_neutral)

    def test_completion_popup_text_has_padding(self) -> None:
        completion = KCompletionBox()
        completion.resize(320, 40)
        completion.ensurePolished()
        option = QStyleOptionViewItem()
        option.initFrom(completion)
        option.rect = QRect(0, 0, 300, 34)
        option.text = "/home/user/projects/"
        option.state |= QStyle.StateFlag.State_Selected
        option.palette.setColor(QPalette.ColorRole.Base, QColor("#ffffff"))
        option.palette.setColor(QPalette.ColorRole.Text, QColor("#202020"))
        option.palette.setColor(QPalette.ColorRole.Highlight, QColor("#d0d0d0"))
        option.palette.setColor(QPalette.ColorRole.HighlightedText, QColor("#202020"))
        image = QImage(option.rect.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(QColor("#ffffff"))
        painter = QPainter(image)
        completion.style().drawControl(
            QStyle.ControlElement.CE_ItemViewItem, option, painter, completion
        )
        painter.end()
        text_bounds = dark_pixel_bounds(image)
        self.assertFalse(text_bounds.isEmpty())
        self.assertGreaterEqual(text_bounds.left(), 16)

    def test_url_navigator_toggle_arrow_is_smaller(self) -> None:
        toggle_bounds = rendered_down_arrow_bounds(KUrlNavigatorToggleButton())
        generic_bounds = rendered_down_arrow_bounds(QToolButton())
        self.assertFalse(toggle_bounds.isEmpty())
        self.assertLess(toggle_bounds.width(), generic_bounds.width())

    def test_completion_popup_border_is_light(self) -> None:
        completion = KCompletionBox()
        completion.resize(320, 80)
        completion.ensurePolished()

        option = QStyleOptionFrame()
        option.initFrom(completion)
        option.rect = QRect(completion.rect())
        option.frameShape = QFrame.Shape.StyledPanel
        option.palette.setColor(QPalette.ColorRole.Base, QColor("#ffffff"))
        option.palette.setColor(QPalette.ColorRole.Text, QColor("#202020"))

        image = QImage(completion.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(QColor("#ffffff"))
        painter = QPainter(image)
        completion.style().drawControl(
            QStyle.ControlElement.CE_ShapedFrame,
            option,
            painter,
            completion,
        )
        painter.end()

        border = min(
            (image.pixelColor(image.width() // 2, y) for y in range(2)),
            key=lambda color: color.value(),
        )
        self.assertGreater(border.value(), 180)
        self.assertLess(
            max(border.red(), border.green(), border.blue())
            - min(border.red(), border.green(), border.blue()),
            5,
        )


if __name__ == "__main__":
    unittest.main()
