#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Run a Qt style contract test with an isolated Klassy configuration."""

from __future__ import annotations

import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile


MODES = {
    "traditional": (False, False, False, False),
    "adwaita": (True, False, False, False),
    "adwaita-compact": (True, True, False, False),
    "adwaita-elevated": (True, False, True, False),
    "adwaita-translucent": (True, False, False, True),
}


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--mode", choices=MODES, required=True)
    parser.add_argument("--plugin-root", type=Path, required=True)
    parser.add_argument("--sidebar-current-tint", type=int, default=0)
    parser.add_argument("--library-root", type=Path, required=True)
    parser.add_argument("--script", type=Path, required=True)
    return parser.parse_args()


def main() -> int:
    arguments = parse_arguments()
    is_adwaita, is_compact, has_depth, translucent = MODES[arguments.mode]

    with tempfile.TemporaryDirectory(prefix="klassy-style-test-") as config_home:
        config_root = Path(config_home)
        klassy_config = config_root / "klassy" / "klassyrc"
        klassy_config.parent.mkdir(parents=True)
        klassy_config.write_text(
            "[Style]\n"
            f"AdwaitaMode={'true' if is_adwaita else 'false'}\n"
            f"AdwaitaCompactMode={'true' if is_compact else 'false'}\n"
            "AdwaitaShowIconsOnPushButtons=true\n"
            f"DepthMode={1 if has_depth else 0}\n"
            "DepthWellTone=40,60,80\n"
            f"SidebarBackground=200,210,230{',204' if translucent else ''}\n"
            f"SidebarCurrentTint={arguments.sidebar_current_tint}\n"
            f"WindowOpacity={60 if translucent else 100}\n",
            encoding="utf-8",
        )
        (config_root / "kdeglobals").write_text(
            "[KDE]\nShowIconsOnPushButtons=false\n",
            encoding="utf-8",
        )

        environment = os.environ.copy()
        environment.update(
            {
                "EXPECTED_ADWAITA": "1" if is_adwaita else "0",
                "EXPECTED_COMPACT": "1" if is_compact else "0",
                "EXPECTED_DEPTH": "1" if has_depth else "0",
                "EXPECTED_TRANSLUCENT": "1" if translucent else "0",
                "EXPECTED_SIDEBAR_CURRENT_TINT": str(arguments.sidebar_current_tint),
                "KLASSY_STYLE_CONTRACT_TEST": "1",
                "QT_QPA_PLATFORM": "offscreen",
                "QT_STYLE_OVERRIDE": "Klassy",
                "QT_PLUGIN_PATH": str(arguments.plugin_root.resolve()),
                "XDG_CONFIG_HOME": str(config_root),
            }
        )
        library_path = str(arguments.library_root.resolve())
        if inherited_path := environment.get("LD_LIBRARY_PATH"):
            library_path = f"{library_path}{os.pathsep}{inherited_path}"
        environment["LD_LIBRARY_PATH"] = library_path

        completed = subprocess.run(
            [sys.executable, str(arguments.script.resolve())],
            check=False,
            env=environment,
        )
        return completed.returncode


if __name__ == "__main__":
    raise SystemExit(main())
