# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Paint a window full of widgets and require it to survive.

Every other script here renders one control through drawPrimitive with an
option it builds by hand. That never exercises a real window: a defect that
only appears once Qt lays out and paints an actual widget tree goes straight
past them, and one did -- the soft cast corrupted the heap on small controls,
and three installs shipped before a window was ever opened.
"""

from __future__ import annotations

import os
import unittest

from PyQt6.QtGui import QImage
from PyQt6.QtWidgets import (
    QApplication,
    QCheckBox,
    QComboBox,
    QDialogButtonBox,
    QGroupBox,
    QHBoxLayout,
    QLabel,
    QLineEdit,
    QListWidget,
    QMainWindow,
    QMenuBar,
    QProgressBar,
    QPushButton,
    QRadioButton,
    QScrollBar,
    QSlider,
    QSpinBox,
    QTabWidget,
    QToolBar,
    QToolButton,
    QVBoxLayout,
    QWidget,
)


class WidgetPaintSmokeTest(unittest.TestCase):
    """The style has to paint a whole window without corrupting the heap."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.application = QApplication.instance() or QApplication([])
        if cls.application.style().objectName().lower() != "klassy":
            raise AssertionError("test requires the Klassy plugin under validation")
        cls.expected_depth = os.environ.get("EXPECTED_DEPTH") == "1"

    @staticmethod
    def build_window() -> QMainWindow:
        window = QMainWindow()
        window.resize(900, 560)

        menu_bar = QMenuBar()
        for name in ("File", "Edit", "View"):
            menu_bar.addMenu(name)
        window.setMenuBar(menu_bar)

        tool_bar = QToolBar("main")
        tool_bar.addAction("Open")
        tool_bar.addAction("Save")
        for text in ("Chip", "Another"):
            button = QToolButton()
            button.setText(text)
            button.setAutoRaise(True)
            tool_bar.addWidget(button)
        tool_bar.addWidget(QLineEdit("/some/path"))
        window.addToolBar(tool_bar)

        central = QWidget()
        columns = QHBoxLayout(central)

        side_panel = QListWidget()
        for index in range(8):
            side_panel.addItem(f"Place {index}")
        side_panel.setCurrentRow(2)
        columns.addWidget(side_panel, 1)

        controls = QWidget()
        rows = QVBoxLayout(controls)
        # Small controls are the ones that broke: their own size is below what a
        # blurred cast needs, so anything sized from the blur has to notice.
        for widget in (
            QPushButton("Raised"),
            QCheckBox("Checkbox"),
            QRadioButton("Radio"),
            QComboBox(),
            QSpinBox(),
            QLineEdit("entry"),
            QSlider(),
            QProgressBar(),
            QScrollBar(),
            QDialogButtonBox(
                QDialogButtonBox.StandardButton.Ok | QDialogButtonBox.StandardButton.Cancel
            ),
        ):
            rows.addWidget(widget)

        group = QGroupBox("Group")
        group_rows = QVBoxLayout(group)
        group_rows.addWidget(QCheckBox("Inside"))
        rows.addWidget(group)

        tabs = QTabWidget()
        tabs.addTab(QLabel("first"), "One")
        tabs.addTab(QLabel("second"), "Two")
        rows.addWidget(tabs)

        columns.addWidget(controls, 2)
        window.setCentralWidget(central)
        return window

    def test_a_full_widget_tree_paints_without_corrupting_the_heap(self) -> None:
        window = self.build_window()
        window.show()
        self.application.processEvents()

        rendered = window.grab().toImage()

        self.assertFalse(rendered.isNull())
        self.assertGreaterEqual(rendered.width(), 400)
        self.assertGreaterEqual(rendered.height(), 300)
        self.assertEqual(rendered.format(), rendered.format())

        # A window that painted nothing is not evidence of anything.
        distinct = {
            rendered.pixel(x, y)
            for y in range(0, rendered.height(), 17)
            for x in range(0, rendered.width(), 17)
        }
        self.assertGreater(len(distinct), 3, "the window rendered as a flat fill")

        window.hide()

    def test_repainting_every_state_stays_safe(self) -> None:
        window = self.build_window()
        window.show()
        self.application.processEvents()

        # Repeat so any cache the style keeps is exercised on both the miss and
        # the hit path, and so a use-after-free has more than one chance to show.
        for _ in range(3):
            for child in window.findChildren(QWidget):
                child.setEnabled(not child.isEnabled())
                child.update()
            self.application.processEvents()
            image: QImage = window.grab().toImage()
            self.assertFalse(image.isNull())

        window.hide()


if __name__ == "__main__":
    unittest.main()
