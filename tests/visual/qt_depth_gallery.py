#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Small inspection surface for native Qt tabs and button states."""

from __future__ import annotations

import sys

from PyQt6.QtGui import QPalette
from PyQt6.QtWidgets import (
    QApplication,
    QHBoxLayout,
    QLabel,
    QPushButton,
    QTabWidget,
    QVBoxLayout,
    QWidget,
)


def page(label: str) -> QWidget:
    widget = QWidget()
    layout = QVBoxLayout(widget)
    layout.addWidget(QLabel(label))
    layout.addStretch(1)
    return widget


def main() -> int:
    application = QApplication(sys.argv)
    application.setApplicationName("Klassy native depth inspection")
    if application.style().objectName().lower() != "klassy":
        raise AssertionError("inspection requires the Klassy plugin under validation")

    window = QWidget()
    window.setWindowTitle("Klassy native depth inspection")
    window.setAccessibleName("Klassy native depth inspection")
    window.resize(680, 300)

    root = QVBoxLayout(window)
    root.setContentsMargins(24, 24, 24, 24)
    root.setSpacing(18)

    tabs = QTabWidget(window)
    tabs.setAccessibleName("Native tabs")
    tabs.addTab(page("Active tab content"), "Active")
    tabs.addTab(page("Inactive tab content"), "Inactive")
    root.addWidget(tabs)

    actions = QHBoxLayout()
    actions.setSpacing(10)
    neutral = QPushButton("Neutral", window)
    neutral.setAccessibleName("Neutral button")
    suggested = QPushButton("Suggested", window)
    suggested.setAccessibleName("Suggested button")
    suggested_palette = QPalette(suggested.palette())
    for group in (
        QPalette.ColorGroup.Active,
        QPalette.ColorGroup.Inactive,
        QPalette.ColorGroup.Disabled,
    ):
        suggested_palette.setColor(
            group,
            QPalette.ColorRole.Button,
            suggested_palette.color(group, QPalette.ColorRole.Highlight),
        )
        suggested_palette.setColor(
            group,
            QPalette.ColorRole.ButtonText,
            suggested_palette.color(group, QPalette.ColorRole.HighlightedText),
        )
    suggested.setPalette(suggested_palette)
    checked = QPushButton("Checked", window)
    checked.setAccessibleName("Checked button")
    checked.setCheckable(True)
    checked.setChecked(True)
    disabled = QPushButton("Disabled", window)
    disabled.setAccessibleName("Disabled button")
    disabled.setEnabled(False)
    actions.addWidget(neutral)
    actions.addWidget(suggested)
    actions.addWidget(checked)
    actions.addWidget(disabled)
    actions.addStretch(1)
    root.addLayout(actions)

    window.show()
    return application.exec()


if __name__ == "__main__":
    raise SystemExit(main())
