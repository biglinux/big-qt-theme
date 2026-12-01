#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Run a Qt style contract test with an isolated style configuration."""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path

# The [Style] keys of each button look BigStyle writes.
BUTTON_LOOKS = {
    "plain": "",
    "tonal": "ButtonTonal=true\n",
    "moulded": (
        "DepthMoulded=true\n"
        "DepthMouldLitAlpha=80\n"
        "DepthCastAlpha=30\n"
        "DepthCastOffset=3\n"
        "DepthCastBlur=7\n"
        "DepthCastTone=60,70,90\n"
        "DepthRingAlpha=0\n"
        "DepthFaceLit=0\n"
        "DepthFaceShade=0\n"
    ),
}

# Compact, depth, translucent, high contrast.
MODES = {
    "adwaita": (False, False, False, False),
    "adwaita-compact": (True, False, False, False),
    "adwaita-elevated": (False, True, False, False),
    "adwaita-translucent": (False, False, True, False),
    "adwaita-high-contrast": (False, False, False, True),
}


def private_bus_config(directory: Path) -> str:
    """Return the configuration of a session bus of the test's own, listening in `directory`."""
    template = Path(__file__).with_name("private-session-bus.conf.in")
    # A D-Bus address escapes every byte outside these as %XX, which also
    # keeps the XML free of & and <.
    safe = frozenset(
        b"-_/.*0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ"
    )
    escaped = "".join(
        chr(byte) if byte in safe else f"%{byte:02X}" for byte in os.fsencode(directory)
    )
    return template.read_text(encoding="utf-8").replace("@BUS_DIRECTORY@", escaped)


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--mode", choices=MODES, required=True)
    parser.add_argument("--plugin-root", type=Path, required=True)
    parser.add_argument("--sidebar-current-tint", type=int, default=0)
    parser.add_argument(
        "--layout", choices=("integrated", "floating"), default="integrated"
    )
    parser.add_argument("--buttons", choices=BUTTON_LOOKS, default="plain")
    # Qt's portal theme fills QAccessibilityHints from the portal; offscreen's own
    # leaves them empty. `big` is this project's theme, which names the style itself.
    parser.add_argument("--platform-theme", choices=("xdgdesktopportal", "big"))
    parser.add_argument("--animation-duration-factor", type=float, default=1.0)
    # The stand-in compositor (offscreen_window_effects.cpp) offers no blur.
    parser.add_argument("--no-blur", action="store_true")
    parser.add_argument("--library-root", type=Path, required=True)
    parser.add_argument("--script", type=Path, required=True)
    return parser.parse_args()


def write_configuration(config_root: Path, arguments: argparse.Namespace) -> None:
    is_compact, has_depth, translucent, _ = MODES[arguments.mode]
    (config_root / "big-qt-themerc").write_text(
        "[Style]\n"
        f"AdwaitaCompactMode={'true' if is_compact else 'false'}\n"
        "AdwaitaShowIconsOnPushButtons=true\n"
        f"DepthMode={1 if has_depth else 0}\n"
        "DepthWellTone=40,60,80\n"
        f"SidebarBackground=200,210,230{',204' if translucent else ''}\n"
        f"SidebarCurrentTint={arguments.sidebar_current_tint}\n"
        f"WindowOpacity={60 if translucent else 100}\n"
        f"MenuOpacity={60 if translucent else 100}\n"
        f"Layout={arguments.layout}\n"
        "LayoutPlane=207,211,218\n"
        "LayoutView=252,253,255\n"
        "LayoutGap=6\n"
        "LayoutRadius=9\n"
        "LayoutInnerRadius=4\n"
        "LayoutCast=0\n"
        f"{BUTTON_LOOKS[arguments.buttons]}"
        # BigStyle gives the bars the window's opacity.
        "[TitleBarOpacity]\n"
        f"TitleBarOpacityActive={60 if translucent else 100}\n"
        f"TitleBarOpacityInactive={60 if translucent else 100}\n",
        encoding="utf-8",
    )
    # A header colour gives the menu and tool bars a plane of their own.
    header = "[Colors:Header]\nBackgroundNormal=200,210,230\n" if translucent else ""
    (config_root / "kdeglobals").write_text(
        "[KDE]\n"
        "ShowIconsOnPushButtons=false\n"
        f"AnimationDurationFactor={arguments.animation_duration_factor}\n"
        f"{header}",
        encoding="utf-8",
    )


def isolated_environment(
    config_root: Path, arguments: argparse.Namespace
) -> dict[str, str]:
    is_compact, has_depth, translucent, high_contrast = MODES[arguments.mode]
    environment = os.environ.copy()
    environment.update(
        {
            "EXPECTED_COMPACT": "1" if is_compact else "0",
            "EXPECTED_DEPTH": "1" if has_depth else "0",
            "EXPECTED_TRANSLUCENT": "1" if translucent else "0",
            "EXPECTED_BLUR": "0" if arguments.no_blur else "1",
            "EXPECTED_HIGH_CONTRAST": "1" if high_contrast else "0",
            "EXPECTED_SIDEBAR_CURRENT_TINT": str(arguments.sidebar_current_tint),
            "EXPECTED_LAYOUT": arguments.layout,
            "EXPECTED_BUTTONS": arguments.buttons,
            "EXPECTED_ANIMATION_DURATION_FACTOR": str(
                arguments.animation_duration_factor
            ),
            # The suites import a module beside them; no cache in the source tree.
            "PYTHONDONTWRITEBYTECODE": "1",
            "QT_QPA_PLATFORM": "offscreen",
            "QT_STYLE_OVERRIDE": "Big",
            "QT_PLUGIN_PATH": str(arguments.plugin_root.resolve()),
            "STYLE_PLUGIN_ROOT": str(arguments.plugin_root.resolve()),
            "XDG_CONFIG_HOME": str(config_root),
            # The system's big-qt-themerc and kdeglobals must not reach the mode either.
            "XDG_CONFIG_DIRS": str(config_root),
            "XDG_DATA_HOME": str(config_root / "data"),
        }
    )
    # The desktop's platform theme sets fonts and palettes, and its portal
    # high contrast; neither belongs to the mode under test.
    environment.pop("QT_QPA_PLATFORMTHEME", None)
    if arguments.platform_theme:
        environment["QT_QPA_PLATFORMTHEME"] = arguments.platform_theme
    if arguments.platform_theme == "big":
        del environment["QT_STYLE_OVERRIDE"]
        # The theme leaves a desktop named KDE alone to Plasma's.
        environment["XDG_CURRENT_DESKTOP"] = "big-compositor:big"
    environment.pop("BIG_QT_THEME_TEST_NO_BLUR", None)
    if arguments.no_blur:
        environment["BIG_QT_THEME_TEST_NO_BLUR"] = "1"
    # Unset, libdbus falls back to $XDG_RUNTIME_DIR/bus, the desktop's.
    environment["DBUS_SESSION_BUS_ADDRESS"] = f"unix:path={config_root / 'no-bus'}"
    library_path = str(arguments.library_root.resolve())
    if inherited_path := environment.get("LD_LIBRARY_PATH"):
        library_path = f"{library_path}{os.pathsep}{inherited_path}"
    environment["LD_LIBRARY_PATH"] = library_path
    return environment


def main() -> int:
    arguments = parse_arguments()
    high_contrast = MODES[arguments.mode][3]

    with tempfile.TemporaryDirectory(prefix="big-qt-theme-test-") as config_home:
        config_root = Path(config_home)
        write_configuration(config_root, arguments)
        environment = isolated_environment(config_root, arguments)

        command = [sys.executable, str(arguments.script.resolve())]
        if high_contrast:
            # The style takes high contrast from the settings portal only.
            bus_config = config_root / "session.conf"
            bus_config.write_text(private_bus_config(config_root), encoding="utf-8")
            portal = Path(__file__).with_name("contrast_portal.py")
            command = [
                "dbus-run-session",
                f"--config-file={bus_config}",
                "--",
                sys.executable,
                str(portal),
                *command,
            ]
        completed = subprocess.run(
            command,
            check=False,
            env=environment,
        )
        return completed.returncode


if __name__ == "__main__":
    raise SystemExit(main())
