# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Regression checks for Adwaita fields, frames, scrollbars and sliders."""

from __future__ import annotations

import unittest

from color_metrics import contrast_ratio
from PyQt6.QtCore import QEvent, QObject, QPointF, QRect, Qt
from PyQt6.QtGui import (
    QColor,
    QFocusEvent,
    QFont,
    QFontMetrics,
    QHoverEvent,
    QIcon,
    QImage,
    QPainter,
    QPaintEvent,
    QPalette,
    QPixmap,
    QRegion,
    QStandardItemModel,
)
from PyQt6.QtTest import QTest
from PyQt6.QtWidgets import (
    QApplication,
    QComboBox,
    QFrame,
    QGroupBox,
    QHBoxLayout,
    QHeaderView,
    QLineEdit,
    QListView,
    QMainWindow,
    QScrollBar,
    QSlider,
    QSplitter,
    QStyle,
    QStyleOption,
    QStyleOptionGroupBox,
    QStyleOptionHeader,
    QStyleOptionHeaderV2,
    QStyleOptionSlider,
    QTableView,
    QTabWidget,
    QTextEdit,
    QWidget,
)
from style_under_test import big_application


def scrollbar_option(
    scrollbar: QScrollBar, orientation: Qt.Orientation
) -> QStyleOptionSlider:
    option = QStyleOptionSlider()
    option.initFrom(scrollbar)
    option.rect = QRect(scrollbar.rect())
    option.orientation = orientation
    option.minimum = scrollbar.minimum()
    option.maximum = scrollbar.maximum()
    option.pageStep = scrollbar.pageStep()
    option.sliderPosition = scrollbar.sliderPosition()
    option.sliderValue = scrollbar.value()
    if orientation == Qt.Orientation.Horizontal:
        option.state |= QStyle.StateFlag.State_Horizontal
    return option


def scrollbar_geometry(
    scrollbar: QScrollBar, option: QStyleOptionSlider
) -> tuple[QRect, QRect, QRect, QStyle.SubControl]:
    style = scrollbar.style()
    controls = (
        QStyle.SubControl.SC_ScrollBarSubLine,
        QStyle.SubControl.SC_ScrollBarAddLine,
        QStyle.SubControl.SC_ScrollBarGroove,
    )
    sub_line, add_line, groove = (
        style.subControlRect(
            QStyle.ComplexControl.CC_ScrollBar, option, control, scrollbar
        )
        for control in controls
    )
    edge_control = style.hitTestComplexControl(
        QStyle.ComplexControl.CC_ScrollBar,
        option,
        scrollbar.rect().topLeft(),
        scrollbar,
    )
    return sub_line, add_line, groove, edge_control


class SelectionKeepingEditor(QTextEdit):
    """Set its own selection back whenever it paints, as Telegram's message field."""

    def __init__(self, selection: QColor) -> None:
        super().__init__()
        self.selection = selection
        self.palette_changes = 0

    def changeEvent(self, event: QEvent | None) -> None:
        if event is not None and event.type() == QEvent.Type.PaletteChange:
            self.palette_changes += 1
        super().changeEvent(event)

    def paintEvent(self, event: QPaintEvent | None) -> None:
        palette = self.palette()
        if palette.color(QPalette.ColorRole.Highlight) != self.selection:
            palette.setColor(QPalette.ColorRole.Highlight, self.selection)
            self.setPalette(palette)
        super().paintEvent(event)


class PaintRecorder(QObject):
    """Collect the region each paint of the watched widget covers."""

    def __init__(self) -> None:
        super().__init__()
        self.region = QRegion()

    def eventFilter(self, watched: QObject | None, event: QEvent | None) -> bool:
        if event is not None and event.type() == QEvent.Type.Paint:
            self.region += event.region()
        return False


class AdwaitaFrameTest(unittest.TestCase):
    """Verify Adwaita frame, entry, and scrollbar behavior."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()

    def test_group_box_uses_window_surface(self) -> None:
        palette = QPalette(self.application.palette())
        palette.setColor(QPalette.ColorRole.Window, QColor("#e9e7e5"))
        palette.setColor(QPalette.ColorRole.Button, QColor("#d4d0cc"))

        window = QWidget()
        window.setPalette(palette)
        window.setAutoFillBackground(True)
        window.resize(220, 140)
        group = QGroupBox("Format", window)
        group.setGeometry(10, 10, 200, 120)
        window.ensurePolished()
        group.ensurePolished()

        image = QImage(window.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(Qt.GlobalColor.transparent)
        window.render(image)
        interior = image.pixelColor(110, 90)

        window_surface = palette.color(QPalette.ColorRole.Window)
        self.assertEqual(interior, window_surface)

    def test_flat_group_title_fits_font(self) -> None:
        title = "Flat title"
        for pixel_size in (0, 20):
            with self.subTest(pixel_size=pixel_size):
                parent = QWidget()
                font = QFont(self.application.font())
                expected = QFont(font)
                if pixel_size:
                    font.setPixelSize(pixel_size)
                    parent.setFont(font)
                    expected.setPixelSize(22)
                else:
                    expected.setPointSizeF(font.pointSizeF() * 1.1)
                expected.setBold(True)
                metrics = QFontMetrics(expected)
                group = QGroupBox(title, parent)
                group.setFlat(True)
                group.resize(300, 100)
                group.ensurePolished()
                option = QStyleOptionGroupBox()
                group.initStyleOption(option)

                label, contents = (
                    group.style().subControlRect(
                        QStyle.ComplexControl.CC_GroupBox, option, control, group
                    )
                    for control in (
                        QStyle.SubControl.SC_GroupBoxLabel,
                        QStyle.SubControl.SC_GroupBoxContents,
                    )
                )
                self.assertEqual(
                    label.size(),
                    metrics.size(Qt.TextFlag.TextShowMnemonic.value, title),
                )
                self.assertGreater(contents.top(), label.bottom())
                image = group.grab().toImage()
                background = image.pixelColor(image.width() - 1, label.center().y())
                inked = [
                    x
                    for x in range(image.width())
                    for y in range(label.top(), label.bottom() + 1)
                    if image.pixelColor(x, y) != background
                ]
                self.assertLessEqual(max(inked), label.right())

    def test_scrollbar_has_no_arrow_buttons(self) -> None:
        for orientation in (Qt.Orientation.Horizontal, Qt.Orientation.Vertical):
            with self.subTest(orientation=orientation):
                scrollbar = QScrollBar(orientation)
                scrollbar.resize(
                    180, 20
                ) if orientation == Qt.Orientation.Horizontal else scrollbar.resize(
                    20, 180
                )
                scrollbar.setRange(0, 100)
                scrollbar.setPageStep(20)
                scrollbar.setValue(50)
                scrollbar.ensurePolished()

                option = scrollbar_option(scrollbar, orientation)
                sub_line, add_line, groove, edge_control = scrollbar_geometry(
                    scrollbar, option
                )

                self.assertTrue(sub_line.isEmpty())
                self.assertTrue(add_line.isEmpty())
                self.assertNotIn(
                    edge_control,
                    (
                        QStyle.SubControl.SC_ScrollBarSubLine,
                        QStyle.SubControl.SC_ScrollBarAddLine,
                    ),
                )
                major_length = (
                    groove.width()
                    if orientation == Qt.Orientation.Horizontal
                    else groove.height()
                )
                self.assertGreaterEqual(major_length, 170)

    def test_dock_resize_handle_is_seamless(self) -> None:
        style = self.application.style()

        def render_control(widget: QWidget, is_dock_handle: bool) -> QImage:
            widget.resize(1, 40)
            widget.ensurePolished()
            option = QStyleOption()
            option.initFrom(widget)
            option.rect = QRect(widget.rect())
            option.palette.setColor(QPalette.ColorRole.Window, QColor("#2e2e32"))
            option.palette.setColor(QPalette.ColorRole.WindowText, QColor("#ffffff"))
            image = QImage(widget.size(), QImage.Format.Format_ARGB32_Premultiplied)
            image.fill(QColor("#2e2e32"))
            painter = QPainter(image)
            if is_dock_handle:
                style.drawPrimitive(
                    QStyle.PrimitiveElement.PE_IndicatorDockWidgetResizeHandle,
                    option,
                    painter,
                    widget,
                )
            else:
                style.drawControl(
                    QStyle.ControlElement.CE_Splitter, option, painter, widget
                )
            painter.end()
            return image

        dock_resize_handle = render_control(QMainWindow(), True)
        splitter = QSplitter()
        splitter.addWidget(QWidget())
        splitter.addWidget(QWidget())
        regular_separator = render_control(splitter.handle(1), False)
        background = QColor("#2e2e32")

        self.assertEqual(dock_resize_handle.pixelColor(0, 20), background)
        separator = regular_separator.pixelColor(0, 20)
        self.assertNotEqual(separator, background)
        self.assertLessEqual(abs(separator.value() - background.value()), 30)

    def assert_placeholder_contrast(self, is_enabled: bool) -> None:
        surface = QWidget()
        surface_palette = surface.palette()
        surface_palette.setColor(QPalette.ColorRole.Window, QColor("#2e2e32"))
        surface.setPalette(surface_palette)

        entry = QLineEdit(surface)
        entry_palette = entry.palette()
        entry_palette.setColor(QPalette.ColorRole.Window, QColor("#2e2e32"))
        entry_palette.setColor(QPalette.ColorRole.Base, QColor("#1d1d20"))
        entry_palette.setColor(QPalette.ColorRole.Text, QColor("#ffffff"))
        entry_palette.setColor(QPalette.ColorRole.PlaceholderText, QColor("#666666"))
        entry.setPalette(entry_palette)
        entry.setPlaceholderText("Search")
        entry.setEnabled(is_enabled)
        entry.ensurePolished()

        group = (
            QPalette.ColorGroup.Active if is_enabled else QPalette.ColorGroup.Disabled
        )
        palette = entry.palette()
        self.assertGreaterEqual(
            contrast_ratio(
                palette.color(group, QPalette.ColorRole.PlaceholderText),
                palette.color(group, QPalette.ColorRole.Base),
            ),
            # Text takes 4.5:1; a disabled field is exempt, kept at 3:1.
            4.5 if is_enabled else 3.0,
        )

    def test_header_label_reads_at_text_contrast(self) -> None:
        # A column header's label is dimmed at rest, but it is text: 4.5:1.
        for window, base, text in (
            ("#efefef", "#ffffff", "#1f1f1f"),
            ("#2e2e32", "#222227", "#ffffff"),
            # The header's view surface lighter than a black window.
            ("#000000", "#303030", "#ffffff"),
        ):
            with self.subTest(window=window):
                header = QHeaderView(Qt.Orientation.Horizontal)
                option = QStyleOptionHeader()
                option.initFrom(header)
                option.rect = QRect(0, 0, 160, 26)
                option.text = "Name"
                option.state = QStyle.StateFlag.State_Enabled
                for role, color in (
                    (QPalette.ColorRole.Window, window),
                    (QPalette.ColorRole.Base, base),
                    (QPalette.ColorRole.WindowText, text),
                ):
                    option.palette.setColor(role, QColor(color))
                for surface in (window, base):
                    image = QImage(160, 26, QImage.Format.Format_ARGB32_Premultiplied)
                    image.fill(QColor(surface))
                    painter = QPainter(image)
                    header.style().drawControl(
                        QStyle.ControlElement.CE_HeaderLabel, option, painter, header
                    )
                    painter.end()
                    label = max(
                        (image.pixelColor(x, y) for y in range(26) for x in range(160)),
                        key=lambda pixel: contrast_ratio(pixel, QColor(surface)),
                    )
                    self.assertGreaterEqual(
                        contrast_ratio(label, QColor(surface)), 4.5, label.name()
                    )

    def test_long_header_label_starts_at_its_section(self) -> None:
        # A label wider than its section, left unelided, starts at the section's
        # leading edge instead of losing letters on both sides of its center; an
        # elided one keeps its room, where Qt ends it with an ellipsis.
        header = QHeaderView(Qt.Orientation.Horizontal)
        for elide in (Qt.TextElideMode.ElideNone, Qt.TextElideMode.ElideRight):
            with self.subTest(elide=elide.name):
                option = QStyleOptionHeaderV2()
                option.initFrom(header)
                option.text = "Máscara de rede"
                option.textElideMode = elide
                option.textAlignment = Qt.AlignmentFlag.AlignCenter
                option.state = QStyle.StateFlag.State_Enabled
                option.palette.setColor(QPalette.ColorRole.Window, QColor("#ffffff"))
                option.palette.setColor(QPalette.ColorRole.WindowText, QColor("#000000"))
                # A 60 px section from x 20, given as QHeaderView gives the label's room.
                option.rect = QRect(20, 0, 60, 26)
                option.rect = header.style().subElementRect(
                    QStyle.SubElement.SE_HeaderLabel, option, header
                )
                room = QRect(option.rect)
                image = QImage(120, 26, QImage.Format.Format_ARGB32_Premultiplied)
                image.fill(QColor("#ffffff"))
                painter = QPainter(image)
                header.style().drawControl(
                    QStyle.ControlElement.CE_HeaderLabel, option, painter, header
                )
                painter.end()
                painted = [
                    x
                    for x in range(120)
                    if any(
                        image.pixelColor(x, y) != QColor("#ffffff") for y in range(26)
                    )
                ]
                # Qt clips the label to the room it is drawn in: centered, the
                # first letters fall outside; from the leading edge, the label
                # starts in the section's padding.
                self.assertGreaterEqual(min(painted), 20)
                if elide == Qt.TextElideMode.ElideNone:
                    self.assertLess(min(painted), room.left())
                else:
                    self.assertGreaterEqual(min(painted), room.left())

    def test_combo_stands_as_tall_as_entry(self) -> None:
        # libadwaita gives entries and drop-down buttons one height.
        window = QWidget()
        window.setAutoFillBackground(True)
        row = QHBoxLayout(window)
        entry = QLineEdit()
        combo = QComboBox()
        combo.addItem("Choice")
        row.addWidget(entry)
        row.addWidget(combo)
        window.show()
        self.application.processEvents()
        image = window.grab().toImage()
        window.close()
        background = image.pixelColor(1, 1)

        def face_height(widget: QWidget) -> int:
            x = widget.geometry().left() + 12
            return sum(image.pixelColor(x, y) != background for y in range(image.height()))

        self.assertEqual(face_height(combo), face_height(entry))

    def test_entry_icon_sits_at_entry_padding(self) -> None:
        # libadwaita's entry: padding-left 9px, a 16px icon (_entries.scss).
        line_edit = QLineEdit()
        icon = QPixmap(16, 16)
        icon.fill(Qt.GlobalColor.black)
        line_edit.addAction(QIcon(icon), QLineEdit.ActionPosition.LeadingPosition)
        line_edit.resize(200, 34)
        line_edit.show()
        self.addCleanup(line_edit.close)
        self.assertTrue(QTest.qWaitForWindowExposed(line_edit))

        image = line_edit.grab().toImage()
        middle = line_edit.height() // 2
        dark = [image.pixelColor(x, middle).value() < 64 for x in range(40)]
        left = dark.index(True)

        self.assertEqual((left, dark.index(False, left) - left), (9, 16))

    def test_entry_placeholder_legible_on_raised_surface(self) -> None:
        self.assert_placeholder_contrast(is_enabled=True)

    def test_adwaita_disabled_entry_placeholder_stays_legible(self) -> None:
        self.assert_placeholder_contrast(is_enabled=False)

    def test_tab_pages_sit_in_an_edged_card(self) -> None:
        def render(document_mode: bool) -> tuple[QImage, QRect, QColor]:
            tabs = QTabWidget()
            tabs.setDocumentMode(document_mode)
            tabs.addTab(QWidget(), "General")
            tabs.addTab(QWidget(), "Network")
            tabs.resize(240, 160)
            tabs.show()
            QTest.qWaitForWindowExposed(tabs)
            page = tabs.widget(0)
            pane = QRect(page.mapTo(tabs, page.rect().topLeft()), page.size())
            image = tabs.grab().toImage()
            window = tabs.palette().color(QPalette.ColorRole.Window)
            tabs.close()
            return image, pane, window

        image, pane, window = render(False)
        middle = pane.center().y()
        edge = [image.pixelColor(x, middle) for x in range(0, pane.left())]
        self.assertTrue(any(color != window for color in edge), edge)
        self.assertEqual(image.pixelColor(pane.center()), window)

        image, pane, window = render(True)
        middle = pane.center().y()
        edge = [image.pixelColor(x, middle) for x in range(0, pane.left())]
        self.assertTrue(all(color == window for color in edge), edge)

    def test_table_grid_shows_on_the_view(self) -> None:
        for base, text in (("#ffffff", "#1f1f1f"), ("#222227", "#ffffff")):
            with self.subTest(base=base):
                view = QTableView()
                palette = QPalette(view.palette())
                palette.setColor(QPalette.ColorRole.Base, QColor(base))
                palette.setColor(QPalette.ColorRole.Text, QColor(text))
                # Big's dark palette sets Mid next to the view's color.
                palette.setColor(QPalette.ColorRole.Mid, QColor(base))
                option = QStyleOption()
                option.initFrom(view)
                option.palette = palette
                grid = QColor.fromRgba(
                    view.style().styleHint(
                        QStyle.StyleHint.SH_Table_GridLineColor, option, view
                    )
                    & 0xFFFFFFFF
                )
                self.assertGreaterEqual(contrast_ratio(grid, QColor(base)), 1.2)

    def test_tool_bar_keeps_window_without_title_bar_colours(self) -> None:
        # A scheme with neither a header set nor [WM] colours leaves the bars
        # the scheme's window plane, light here, in both states.
        window = QMainWindow()
        toolbar = window.addToolBar("Tools")
        window.ensurePolished()
        palette = toolbar.palette()
        active = palette.color(QPalette.ColorGroup.Active, QPalette.ColorRole.Window)
        self.assertGreater(active.lightnessF(), 0.5, active.name())
        self.assertEqual(palette.color(QPalette.ColorGroup.Inactive, QPalette.ColorRole.Window).name(), active.name())

    def test_side_panel_has_one_frame(self) -> None:
        frame = QListView()
        frame.setProperty("_kde_side_panel_view", True)
        frame.resize(40, 40)
        frame.ensurePolished()
        self.assertEqual(frame.frameShape(), QFrame.Shape.NoFrame)

    def test_slider_ticks_meet_non_text_contrast(self) -> None:
        # The ticks mark the stops a slider takes: 3:1, as other control edges.
        for window, text in (("#efefef", "#1f1f1f"), ("#2e2e32", "#ffffff")):
            with self.subTest(window=window):
                slider = QSlider(Qt.Orientation.Horizontal)
                slider.setRange(0, 10)
                slider.setTickInterval(5)
                slider.setTickPosition(QSlider.TickPosition.TicksBelow)
                palette = slider.palette()
                palette.setColor(QPalette.ColorRole.Window, QColor(window))
                palette.setColor(QPalette.ColorRole.WindowText, QColor(text))
                slider.setPalette(palette)
                slider.resize(300, 40)
                slider.ensurePolished()
                image = QImage(slider.size(), QImage.Format.Format_ARGB32_Premultiplied)
                image.fill(QColor(window))
                slider.render(image)
                strongest = max(
                    (
                        image.pixelColor(x, y)
                        for y in range(image.height() - 12, image.height())
                        for x in range(140, 300)
                    ),
                    key=lambda pixel: contrast_ratio(pixel, QColor(window)),
                )
                self.assertGreaterEqual(
                    contrast_ratio(strongest, QColor(window)), 3.0, strongest.name()
                )

    def test_idle_scrollbar_handle_meets_non_text_contrast(self) -> None:
        # WCAG 1.4.11: the handle is what shows where the view stands. At rest
        # it stays thin, but reads at 3:1 on light and dark planes.
        for window, text in (("#ffffff", "#1f1f1f"), ("#222227", "#ffffff")):
            with self.subTest(window=window):
                scrollbar = QScrollBar(Qt.Orientation.Vertical)
                scrollbar.resize(20, 100)
                scrollbar.ensurePolished()
                option = scrollbar_option(scrollbar, Qt.Orientation.Vertical)
                option.rect = QRect(scrollbar.rect())
                option.state = QStyle.StateFlag.State_Enabled
                option.activeSubControls = QStyle.SubControl.SC_None
                option.palette.setColor(QPalette.ColorRole.Window, QColor(window))
                option.palette.setColor(QPalette.ColorRole.WindowText, QColor(text))
                image = QImage(
                    scrollbar.size(), QImage.Format.Format_ARGB32_Premultiplied
                )
                image.fill(QColor(window))
                painter = QPainter(image)
                scrollbar.style().drawControl(
                    QStyle.ControlElement.CE_ScrollBarSlider,
                    option,
                    painter,
                    scrollbar,
                )
                painter.end()

                handle = image.pixelColor(image.rect().center())
                self.assertGreaterEqual(
                    contrast_ratio(handle, QColor(window)), 3.0, handle.name()
                )

    def test_slider_ticks_even_at_fractional_scale(self) -> None:
        slider = QSlider(Qt.Orientation.Horizontal)
        slider.setRange(0, 100)
        # Ticks 7 apart fall at every fraction of a pixel at 1.25.
        slider.setTickInterval(7)
        slider.setTickPosition(QSlider.TickPosition.TicksBelow)
        slider.resize(300, 40)
        slider.ensurePolished()
        image = QImage(375, 50, QImage.Format.Format_ARGB32_Premultiplied)
        image.setDevicePixelRatio(1.25)
        image.fill(Qt.GlobalColor.white)
        slider.render(image)

        background = image.pixelColor(image.width() - 1, 0)

        def marks(y: int) -> list[bool]:
            # Right of the handle, which sits at the start.
            return [image.pixelColor(x, y) != background for x in range(60, 375)]

        tick_row = max(y for y in range(image.height()) if any(marks(y)))
        row = marks(tick_row)
        widths = [
            next((n for n, marked in enumerate(row[x:]) if not marked), len(row) - x)
            for x in range(len(row))
            if row[x] and (x == 0 or not row[x - 1])
        ]

        self.assertEqual(len(widths), 13)
        self.assertEqual(set(widths), {1}, widths)

    def render_slider(
        self, colors: dict[QPalette.ColorRole, str]
    ) -> tuple[QImage, QRect]:
        """A horizontal slider at its start, and its handle's rectangle."""
        slider = QSlider(Qt.Orientation.Horizontal)
        slider.resize(200, 30)
        palette = slider.palette()
        for role, color in colors.items():
            palette.setColor(role, QColor(color))
        slider.setPalette(palette)
        slider.ensurePolished()
        image = QImage(slider.size(), QImage.Format.Format_ARGB32_Premultiplied)
        image.fill(QColor(colors[QPalette.ColorRole.Window]))
        slider.render(image)

        option = QStyleOptionSlider()
        slider.initStyleOption(option)
        handle = slider.style().subControlRect(
            QStyle.ComplexControl.CC_Slider,
            option,
            QStyle.SubControl.SC_SliderHandle,
            slider,
        )
        return image, handle

    def test_slider_handle_stays_light_under_a_light_accent(self) -> None:
        # BigStyle's dark schemes pair a light accent with dark text on it.
        image, handle = self.render_slider(
            {
                QPalette.ColorRole.Window: "#282e3a",
                QPalette.ColorRole.Base: "#1e2430",
                QPalette.ColorRole.Highlight: "#84afff",
                QPalette.ColorRole.HighlightedText: "#09152c",
            }
        )
        knob = image.pixelColor(handle.center())

        self.assertGreaterEqual(
            contrast_ratio(knob, QColor("#282e3a")), 3.0, knob.name()
        )

    def test_slider_handle_edge_meets_non_text_contrast(self) -> None:
        # WCAG 1.4.11: a white knob on a near-white window shows only by its edge.
        window = QColor("#f4f7fc")
        image, handle = self.render_slider(
            {
                QPalette.ColorRole.Window: window.name(),
                QPalette.ColorRole.Base: "#ffffff",
                QPalette.ColorRole.WindowText: "#202733",
                QPalette.ColorRole.Text: "#202733",
            }
        )
        row = handle.center().y()
        edge = max(
            (
                image.pixelColor(x, row)
                for x in range(handle.left(), handle.right() + 1)
            ),
            key=lambda pixel: contrast_ratio(pixel, window),
        )

        self.assertGreaterEqual(contrast_ratio(edge, window), 3.0, edge.name())

    def test_field_keeps_selection_it_restores(self) -> None:
        selection = QColor("#c0392b")
        editor = SelectionKeepingEditor(selection)
        editor.resize(200, 80)
        editor.show()
        self.addCleanup(editor.close)
        self.assertTrue(QTest.qWaitForWindowExposed(editor))

        for focus_change in (None, QEvent.Type.FocusIn, QEvent.Type.FocusOut):
            if focus_change is not None:
                QApplication.sendEvent(
                    editor, QFocusEvent(focus_change, Qt.FocusReason.TabFocusReason)
                )
            editor.viewport().repaint()
            settled = editor.palette_changes
            # A style that derives the selection again has every paint change
            # the palette twice, and each change asks for the next paint.
            editor.viewport().repaint()
            self.assertEqual(editor.palette_changes, settled, focus_change)
            self.assertEqual(
                editor.palette().color(QPalette.ColorRole.Highlight).name(),
                selection.name(),
                focus_change,
            )

    def test_palette_reset_keeps_derived_selection(self) -> None:
        editor = QLineEdit()
        editor.ensurePolished()
        derived = editor.palette()

        # Twice: the second reset sets the palette the first one left.
        for _ in range(2):
            editor.setPalette(QPalette())
            for role in (QPalette.ColorRole.Highlight, QPalette.ColorRole.Base):
                self.assertEqual(
                    editor.palette().color(role).name(),
                    derived.color(role).name(),
                    role,
                )

    def test_row_hover_repaints_two_rows(self) -> None:
        # A table selects cells, so Qt repaints only the cells under the
        # pointer; a selected row lightens under it across every column.
        view = QTableView()
        view.setModel(QStandardItemModel(12, 3, view))
        view.resize(320, 360)
        view.selectRow(2)
        view.selectRow(3)
        view.show()
        self.addCleanup(view.close)
        self.assertTrue(QTest.qWaitForWindowExposed(view))
        viewport = view.viewport()
        recorder = PaintRecorder()
        viewport.installEventFilter(recorder)
        rows = []
        for row in range(4):
            cell = view.visualRect(view.model().index(row, 0))
            rows.append(QRect(0, cell.top(), viewport.width(), cell.height()))

        previous = QPointF(rows[2].center())
        QApplication.sendEvent(
            viewport, QHoverEvent(QEvent.Type.HoverMove, previous, previous, previous)
        )
        QApplication.processEvents()
        recorder.region = QRegion()
        point = QPointF(rows[3].center())
        QApplication.sendEvent(
            viewport, QHoverEvent(QEvent.Type.HoverMove, point, point, previous)
        )
        QApplication.processEvents()

        painted = recorder.region
        for row in (2, 3):
            unpainted = QRegion(rows[row]) - painted
            self.assertTrue(unpainted.isEmpty(), (row, unpainted.boundingRect()))
        self.assertFalse(painted.intersects(rows[0]), painted.boundingRect())


if __name__ == "__main__":
    unittest.main()
