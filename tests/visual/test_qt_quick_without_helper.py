# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Without a loadable Qt Quick helper the style warns once and leaves QML controls still."""

from __future__ import annotations

import os
import shutil
import tempfile
import unittest
from pathlib import Path

# Beside a copy of the style and searched before the build's plugins, an empty
# file stands in for a helper that cannot load, whatever an installed package
# puts in the system's plugins. In the build tree: dlopen refuses a plugin on a
# noexec /tmp.
BUILD_PLUGIN_ROOT = Path(os.environ["STYLE_PLUGIN_ROOT"])
BROKEN_PLUGIN_ROOT = tempfile.TemporaryDirectory(
    prefix="no-helper-plugins-", dir=BUILD_PLUGIN_ROOT.parent
)
shutil.copytree(BUILD_PLUGIN_ROOT / "styles", Path(BROKEN_PLUGIN_ROOT.name, "styles"))
Path(BROKEN_PLUGIN_ROOT.name, "big-qt-theme").mkdir()
Path(BROKEN_PLUGIN_ROOT.name, "big-qt-theme", "big-qt-theme6-quick.so").touch()
os.environ["QT_PLUGIN_PATH"] = os.pathsep.join(
    (BROKEN_PLUGIN_ROOT.name, str(BUILD_PLUGIN_ROOT))
)
os.environ["STYLE_PLUGIN_ROOT"] = BROKEN_PLUGIN_ROOT.name
# The environment may silence every category.
os.environ["QT_LOGGING_RULES"] = "big-qt-theme6.warning=true"

from PyQt6.QtCore import (
    QEvent,
    QMessageLogContext,
    QObject,
    QtMsgType,
    qInstallMessageHandler,
)
from PyQt6.QtQml import QQmlApplicationEngine
from PyQt6.QtTest import QTest
from style_under_test import big_application
from test_qt_quick_controls import shown_busy_window

# Long enough for the style's first busy tick to find no helper and stop.
SETTLE_MS = 500
SAMPLE_MS = 300


class AnimationTicks(QObject):
    """Counts the ticks of Qt's animation timer, which runs while any animation does."""

    def __init__(self) -> None:
        super().__init__()
        self.count = 0

    def eventFilter(self, receiver: QObject, event: QEvent) -> bool:
        if event.type() == QEvent.Type.Timer and receiver.inherits("QAnimationDriver"):
            self.count += 1
        return False


class QuickWithoutHelperTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.style_warnings = []

        def keep_style_warning(
            kind: QtMsgType, context: QMessageLogContext, message: str
        ) -> None:
            if kind == QtMsgType.QtWarningMsg and context.category == "big-qt-theme6":
                cls.style_warnings.append(message)

        qInstallMessageHandler(keep_style_warning)
        cls.addClassCleanup(qInstallMessageHandler, None)
        cls.application = big_application()
        cls.engine = QQmlApplicationEngine()
        cls.window = shown_busy_window(cls.engine)
        QTest.qWait(SETTLE_MS)

    def test_one_warning(self) -> None:
        self.window.requestUpdate()
        QTest.qWait(SAMPLE_MS)
        self.assertEqual(len(self.style_warnings), 1, self.style_warnings)

    def test_busy_bar_stops_ticking(self) -> None:
        ticks = AnimationTicks()
        self.application.installEventFilter(ticks)
        QTest.qWait(SAMPLE_MS)
        self.application.removeEventFilter(ticks)
        self.assertEqual(ticks.count, 0)


if __name__ == "__main__":
    unittest.main()
