# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""A running program takes a changed kdeglobals when its writer announces it."""

from __future__ import annotations

import os
import unittest
from pathlib import Path

from private_portal import (
    bus_round_trip,
    main_on_private_bus,
    wait_until,
)
from PyQt6.QtCore import QEvent, QObject
from PyQt6.QtDBus import QDBusConnection, QDBusMessage
from PyQt6.QtGui import QIcon, QPalette
from PyQt6.QtWidgets import QApplication, QWidget
from theme_under_test import theme_application, write_kdeglobals

BEFORE = {
    "Colors:Window": {"BackgroundNormal": "30,40,50"},
    "General": {"font": "DejaVu Sans,13,-1,5,400,0,0,0,0,0,0,0,0,0,0,1"},
    "KDE": {"widgetStyle": "Windows"},
    "Icons": {"Theme": "RedIcons"},
}
AFTER = {
    "Colors:Window": {"BackgroundNormal": "230,220,210"},
    "General": {"font": "DejaVu Serif,15,-1,5,400,0,0,0,0,0,0,0,0,0,0,1"},
    "KDE": {"widgetStyle": "Fusion"},
    "Icons": {"Theme": "BlueIcons"},
}
ICON_COLOURS = {"RedIcons": "#ff0000", "BlueIcons": "#0000ff"}
# KGlobalSettings' change types, as BigStyle sends them.
PALETTE_CHANGED = 0
ICONS_CHANGED = 4
# QEvent::ThemeChange, which PyQt6 leaves unnamed.
THEME_CHANGE = QEvent.Type(210)


def write_icon_themes() -> None:
    for name, colour in ICON_COLOURS.items():
        theme = Path(os.environ["XDG_DATA_HOME"], "icons", name)
        actions = theme / "scalable" / "actions"
        actions.mkdir(parents=True)
        (theme / "index.theme").write_text(
            f"[Icon Theme]\nName={name}\nComment={colour}\nInherits=hicolor\n"
            "Directories=scalable/actions\n\n"
            "[scalable/actions]\nSize=16\nMinSize=8\nMaxSize=256\n"
            "Type=Scalable\nContext=Actions\n",
            encoding="utf-8",
        )
        (actions / "probe.svg").write_text(
            '<svg xmlns="http://www.w3.org/2000/svg" width="16" height="16">'
            f'<rect fill="{colour}" width="16" height="16"/></svg>\n',
            encoding="utf-8",
        )


class ThemeChangeCounter(QObject):
    def __init__(self) -> None:
        super().__init__()
        self.count = 0

    def eventFilter(self, _watched: QObject, event: QEvent) -> bool:
        if event.type() == THEME_CHANGE:
            self.count += 1
        return False


def look() -> dict[str, object]:
    font = QApplication.font()
    return {
        "window": QApplication.palette().color(QPalette.ColorRole.Window).name(),
        "font": (font.family(), font.pointSize()),
        "style": QApplication.style().objectName().lower(),
        "icons": QIcon.themeName(),
    }


def drawn_icon_colour() -> str:
    image = QIcon.fromTheme("probe").pixmap(32, 32).toImage()
    return "none" if image.isNull() else image.pixelColor(16, 16).name()


class ReloadTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        write_kdeglobals(BEFORE)
        write_icon_themes()
        cls.application = theme_application()
        # The theme subscribes once the event loop runs; the round trip then
        # returns after the bus has the subscriptions.
        cls.application.processEvents()
        bus_round_trip(QDBusConnection.sessionBus())

    def setUp(self) -> None:
        self.writer = QDBusConnection.connectToBus(
            QDBusConnection.BusType.SessionBus, "settings-writer"
        )
        self.addCleanup(QDBusConnection.disconnectFromBus, "settings-writer")

    def announce(self, path: str, interface: str, name: str, *arguments: int) -> None:
        signal = QDBusMessage.createSignal(path, interface, name)
        signal.setArguments(list(arguments))
        self.writer.send(signal)

    def notify_change(self, kind: int) -> None:
        self.announce(
            "/KGlobalSettings", "org.kde.KGlobalSettings", "notifyChange", kind, 0
        )

    def wait_for(self, condition) -> None:
        wait_until(condition, self.application.processEvents)

    def handle_announcements(self) -> None:
        """Return once the program has handled all that was announced."""
        bus_round_trip(self.writer)
        bus_round_trip(QDBusConnection.sessionBus())
        # The signals, the restyle they queue, then Qt's theme change.
        for _ in range(5):
            self.application.processEvents()

    def test_announced_change_restyles_once(self) -> None:
        window = QWidget()
        window.show()
        changes = ThemeChangeCounter()
        window.installEventFilter(changes)
        self.assertEqual(
            look(),
            {
                "window": "#1e2832",
                "font": ("DejaVu Sans", 13),
                "style": "windows",
                "icons": "RedIcons",
            },
        )

        write_kdeglobals(AFTER)
        self.notify_change(PALETTE_CHANGED)
        expected = {
            "window": "#e6dcd2",
            "font": ("DejaVu Serif", 15),
            "style": "fusion",
            "icons": "BlueIcons",
        }
        self.wait_for(lambda: look() == expected)
        self.assertEqual(look(), expected)

        # BigStyle announces one change several times over, once per kind, and
        # other programs announce changes to settings the theme does not read.
        self.notify_change(PALETTE_CHANGED)
        self.handle_announcements()
        self.assertEqual(changes.count, 1)

    def test_icon_set_follows_announcement(self) -> None:
        write_kdeglobals(BEFORE)
        self.notify_change(ICONS_CHANGED)
        self.handle_announcements()
        self.assertEqual(drawn_icon_colour(), ICON_COLOURS["RedIcons"])

        write_kdeglobals(BEFORE | {"Icons": {"Theme": "BlueIcons"}})
        self.notify_change(ICONS_CHANGED)
        self.announce("/KIconLoader", "org.kde.KIconLoader", "iconChanged", 0)
        self.wait_for(lambda: drawn_icon_colour() == ICON_COLOURS["BlueIcons"])
        self.assertEqual(drawn_icon_colour(), ICON_COLOURS["BlueIcons"])

        # KIconLoader's announcement alone repaints: it may reach a program
        # after the restyle that notifyChange brought.
        self.handle_announcements()
        window = QWidget()
        window.show()
        changes = ThemeChangeCounter()
        window.installEventFilter(changes)
        self.announce("/KIconLoader", "org.kde.KIconLoader", "iconChanged", 0)
        self.wait_for(lambda: changes.count > 0)
        self.assertEqual(changes.count, 1)


if __name__ == "__main__":
    main_on_private_bus()
