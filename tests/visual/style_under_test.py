# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""The application every suite tests, refused unless it runs the build's style."""

from __future__ import annotations

import os
from pathlib import Path

from PyQt6.QtCore import QMetaObject
from PyQt6.QtWidgets import QApplication


def big_application() -> QApplication:
    application = QApplication.instance() or QApplication([])
    if application.style().objectName().lower() != "big":
        raise AssertionError("test requires the style plugin under validation")
    # Qt falls back to an installed Big style when the build's fails to load.
    styles = Path(os.environ["STYLE_PLUGIN_ROOT"], "styles")
    with open("/proc/self/maps", encoding="utf-8") as maps:
        mapped = {Path(line.split()[5]) for line in maps if len(line.split()) == 6}
    if not any(path.parent == styles for path in mapped):
        raise AssertionError(f"the Big style did not load from {styles}")
    return application


def reload_style_settings(
    application: QApplication, stock: str, settings: str = ""
) -> None:
    """Load the stock settings with these [Style] keys added."""
    Path(os.environ["XDG_CONFIG_HOME"], "big-qt-themerc").write_text(
        stock.replace("[Style]\n", f"[Style]\n{settings}", 1), encoding="utf-8"
    )
    QMetaObject.invokeMethod(application.style(), "configurationChanged")
    application.processEvents()
