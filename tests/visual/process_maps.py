# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""The files this process has mapped, for both the Qt 6 and the Qt 5 suites."""

from __future__ import annotations

from pathlib import Path


def mapped_files() -> set[Path]:
    with open("/proc/self/maps", encoding="utf-8") as maps:
        return {Path(line.split()[5]) for line in maps if len(line.split()) == 6}


def mapped_from(directory: Path) -> bool:
    """Whether a file directly inside `directory` is mapped, a plugin for one."""
    return any(path.parent == directory for path in mapped_files())
