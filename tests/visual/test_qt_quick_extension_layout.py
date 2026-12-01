# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Installed as a Flatpak KStyle extension, the style still finds its Qt Quick helper."""

from __future__ import annotations

import os
import shutil
import tempfile
import unittest
from pathlib import Path

# Flatpak mounts the extension at <plugins>/Big and links only the files of
# Big/styles into <plugins>/styles; the helper stays in Big/big-qt-theme.
BUILD_PLUGIN_ROOT = Path(os.environ["STYLE_PLUGIN_ROOT"])
# In the build tree: dlopen refuses a plugin on a noexec /tmp.
MERGED_PLUGIN_ROOT = tempfile.TemporaryDirectory(
    prefix="extension-plugins-", dir=BUILD_PLUGIN_ROOT.parent
)
MERGED_ROOT = Path(MERGED_PLUGIN_ROOT.name)
EXTENSION_ROOT = MERGED_ROOT / "Big"
for subdirectory in ("styles", "big-qt-theme"):
    (EXTENSION_ROOT / subdirectory).mkdir(parents=True)
    for plugin in (BUILD_PLUGIN_ROOT / subdirectory).iterdir():
        shutil.copy2(plugin, EXTENSION_ROOT / subdirectory)
(MERGED_ROOT / "styles").mkdir()
for style in (EXTENSION_ROOT / "styles").iterdir():
    (MERGED_ROOT / "styles" / style.name).symlink_to(style)
# The stand-in compositor of the other suites.
(MERGED_ROOT / "kf6").symlink_to(BUILD_PLUGIN_ROOT / "kf6")
os.environ["QT_PLUGIN_PATH"] = str(MERGED_ROOT)
# The maps name the style's real file, under Big/styles.
os.environ["STYLE_PLUGIN_ROOT"] = str(EXTENSION_ROOT)

from PyQt6.QtQml import QQmlApplicationEngine
from style_under_test import big_application
from test_qt_quick_controls import mapped_paths, shown_busy_window


class QuickExtensionLayoutTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.application = big_application()
        cls.engine = QQmlApplicationEngine()
        cls.window = shown_busy_window(cls.engine)

    def test_helper_loaded_from_extension(self) -> None:
        helper_directory = EXTENSION_ROOT / "big-qt-theme"
        helpers = {path for path in mapped_paths() if path.parent == helper_directory}
        self.assertTrue(helpers, f"no Qt Quick helper mapped from {helper_directory}")


if __name__ == "__main__":
    unittest.main()
