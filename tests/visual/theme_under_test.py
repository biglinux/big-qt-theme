# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""The application the platform theme suites test, and the kdeglobals it reads."""

from __future__ import annotations

import os
from pathlib import Path

from PyQt6.QtWidgets import QApplication


def write_kdeglobals(groups: dict[str, dict[str, str]]) -> None:
    """Replace the test's kdeglobals with these groups."""
    text = "".join(
        f"[{group}]\n" + "".join(f"{key}={value}\n" for key, value in entries.items())
        for group, entries in groups.items()
    )
    Path(os.environ["XDG_CONFIG_HOME"], "kdeglobals").write_text(text, encoding="utf-8")


def theme_application() -> QApplication:
    """The application, refused unless Qt built it on the build's `big` theme."""
    application = QApplication.instance() or QApplication([])
    themes = Path(os.environ["STYLE_PLUGIN_ROOT"], "platformthemes")
    with open("/proc/self/maps", encoding="utf-8") as maps:
        mapped = {Path(line.split()[5]) for line in maps if len(line.split()) == 6}
    if not any(path.parent == themes for path in mapped):
        raise AssertionError(f"the big platform theme did not load from {themes}")
    return application
