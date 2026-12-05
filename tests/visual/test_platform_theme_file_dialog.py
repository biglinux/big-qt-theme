# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""QFileDialog under the `big` theme asks the portal's file chooser.

The suite speaks for xdg-desktop-portal on a bus of its own: it records each
FileChooser request and answers as the person choosing would.
"""

from __future__ import annotations

import unittest

from private_portal import (
    PORTAL_SERVICE,
    bus_round_trip,
    main_on_private_bus,
    wait_until,
)
from process_maps import mapped_files
from PyQt6.QtCore import (
    QMetaType,
    QObject,
    QUrl,
    pyqtClassInfo,
    pyqtProperty,
    pyqtSlot,
)
from PyQt6.QtDBus import (
    QDBusAbstractAdaptor,
    QDBusArgument,
    QDBusConnection,
    QDBusMessage,
    QDBusObjectPath,
)
from PyQt6.QtWidgets import QDialog, QFileDialog, QLineEdit
from theme_under_test import theme_application, write_kdeglobals

PORTAL_PATH = "/org/freedesktop/portal/desktop"
# The name of the connection that speaks for the portal. Looked up when
# needed: a connection object kept past its test would keep the bus name too.
PORTAL_CONNECTION = "portal"
# The condition types of a FileChooser filter.
GLOB = 0
MIME_TYPE = 1
# The Response codes of a portal request.
CHOSEN = 0
CANCELLED = 1


@pyqtClassInfo("D-Bus Interface", "org.freedesktop.portal.Request")
class Request(QDBusAbstractAdaptor):
    def __init__(self, parent: QObject) -> None:
        super().__init__(parent)
        self.closed = False

    @pyqtSlot()
    def Close(self) -> None:
        self.closed = True


@pyqtClassInfo("D-Bus Interface", "org.freedesktop.portal.FileChooser")
class FileChooser(QDBusAbstractAdaptor):
    """Records each request and exports the Request object the caller awaits."""

    def __init__(self, parent: QObject, version: int) -> None:
        super().__init__(parent)
        self.offered_version = version
        self.version_asked = False
        self.calls: list[dict] = []
        self.requests: list[Request] = []

    @pyqtProperty("uint")
    def version(self) -> int:
        self.version_asked = True
        return self.offered_version

    def record(
        self, method: str, window: str, title: str, options: dict, call: QDBusMessage
    ) -> None:
        caller = call.service().removeprefix(":").replace(".", "_")
        handle = f"{PORTAL_PATH}/request/{caller}/{options['handle_token']}"
        holder = QObject(self)
        self.requests.append(Request(holder))
        portal = QDBusConnection(PORTAL_CONNECTION)
        portal.registerObject(
            handle, holder, QDBusConnection.RegisterOption.ExportAdaptors
        )
        self.calls.append(
            {
                "method": method,
                "window": window,
                "title": title,
                "options": options,
                "handle": handle,
            }
        )
        call.setDelayedReply(True)
        portal.send(call.createReply([QDBusObjectPath(handle)]))

    @pyqtSlot(str, str, "QVariantMap", QDBusMessage)
    def OpenFile(
        self, window: str, title: str, options: dict, call: QDBusMessage
    ) -> None:
        self.record("OpenFile", window, title, options, call)

    @pyqtSlot(str, str, "QVariantMap", QDBusMessage)
    def SaveFile(
        self, window: str, title: str, options: dict, call: QDBusMessage
    ) -> None:
        self.record("SaveFile", window, title, options, call)


def respond(
    connection: str,
    handle: str,
    code: int,
    uris: list[str],
    current_filter: tuple[str, int, str] | None = None,
) -> None:
    """Send a request's Response as the portal types it, (ua{sv})."""
    results = {
        "uris": QDBusArgument(uris, QMetaType.Type.QStringList.value),
    }
    if current_filter:
        name, kind, pattern = current_filter
        # PyQt appends an array only of a type Qt has a name for; the theme
        # registered this one, which travels as (us).
        condition = QMetaType.fromName(b"Big::FileFilterCondition")
        chosen = QDBusArgument()
        chosen.beginStructure()
        chosen.add(name, QMetaType.Type.QString.value)
        chosen.beginArray(condition.id())
        chosen.beginStructure()
        chosen.add(kind, QMetaType.Type.UInt.value)
        chosen.add(pattern, QMetaType.Type.QString.value)
        chosen.endStructure()
        chosen.endArray()
        chosen.endStructure()
        results["current_filter"] = chosen
    signal = QDBusMessage.createSignal(
        handle, "org.freedesktop.portal.Request", "Response"
    )
    signal.setArguments([QDBusArgument(code, QMetaType.Type.UInt.value), results])
    QDBusConnection(connection).send(signal)


class FileDialogTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        write_kdeglobals({"KDE": {"widgetStyle": "Fusion"}})
        cls.application = theme_application()

    def wait_for(self, condition) -> bool:
        return wait_until(condition, self.application.processEvents)

    def let_theme_hear(self) -> None:
        """Return once the theme has handled what the bus sent it so far."""
        bus_round_trip(QDBusConnection.sessionBus())
        for _ in range(5):
            self.application.processEvents()

    def start_portal(self, version: int = 4) -> FileChooser:
        """Serve the file chooser until the test ends, known to the theme."""
        # The object before the name: the theme asks the version as soon as the
        # name appears, and a name with no chooser behind it answers no portal.
        portal = QDBusConnection.connectToBus(
            QDBusConnection.BusType.SessionBus, PORTAL_CONNECTION
        )
        self.addCleanup(QDBusConnection.disconnectFromBus, PORTAL_CONNECTION)
        desktop = QObject()
        self.addCleanup(desktop.deleteLater)
        chooser = FileChooser(desktop, version)
        self.assertTrue(
            portal.registerObject(
                PORTAL_PATH, desktop, QDBusConnection.RegisterOption.ExportAdaptors
            )
        )
        self.assertTrue(portal.registerService(PORTAL_SERVICE))
        self.assertTrue(self.wait_for(lambda: chooser.version_asked))
        self.let_theme_hear()
        return chooser

    def open_dialog(self, chooser: FileChooser, dialog: QFileDialog) -> dict:
        """Open `dialog` and return the request the portal received for it."""
        self.addCleanup(dialog.deleteLater)
        dialog.open()
        self.assertTrue(self.wait_for(lambda: chooser.calls), "no portal request")
        return chooser.calls.pop()

    def setUp(self) -> None:
        # The portal of the test before has left the bus, and the theme knows.
        bus = QDBusConnection.sessionBus().interface()
        self.assertTrue(
            self.wait_for(lambda: not bus.isServiceRegistered(PORTAL_SERVICE).value())
        )
        self.let_theme_hear()

    def test_missing_portal_shows_qt_dialog(self) -> None:
        dialog = QFileDialog()
        self.addCleanup(dialog.deleteLater)
        dialog.open()
        self.assertTrue(dialog.findChildren(QLineEdit), "Qt's own dialog has widgets")

    def test_portal_dialog_loads_no_toolkit(self) -> None:
        chooser = self.start_portal()
        dialog = QFileDialog()
        self.open_dialog(chooser, dialog)
        self.assertEqual(dialog.findChildren(QLineEdit), [], "Qt drew its own dialog")
        toolkits = sorted(
            path.name
            for path in mapped_files()
            if path.name.startswith(("libQt6Quick", "libQt6Qml", "libgtk-", "libgdk-"))
        )
        self.assertEqual(toolkits, [], "the dialog brought a toolkit into the program")

    def test_open_request_reaches_portal(self) -> None:
        chooser = self.start_portal()
        dialog = QFileDialog(None, "Pick pictures", "/usr/share")
        dialog.setFileMode(QFileDialog.FileMode.ExistingFiles)
        dialog.setNameFilters(["Images (*.png *.jpg)", "All files (*)"])
        dialog.selectNameFilter("All files (*)")
        request = self.open_dialog(chooser, dialog)

        options = request["options"]
        self.assertEqual(
            {
                "method": request["method"],
                "title": request["title"],
                "multiple": options["multiple"],
                "directory": options["directory"],
                "modal": options["modal"],
                "current_folder": bytes(options["current_folder"]),
                "filters": options["filters"],
                "current_filter": options["current_filter"],
            },
            {
                "method": "OpenFile",
                "title": "Pick pictures",
                "multiple": True,
                "directory": False,
                "modal": True,
                "current_folder": b"/usr/share\0",
                "filters": [
                    ("Images", [(GLOB, "*.png"), (GLOB, "*.jpg")]),
                    ("All files", [(GLOB, "*")]),
                ],
                "current_filter": ("All files", [(GLOB, "*")]),
            },
        )

        chosen = ["file:///usr/share/a.png", "file:///usr/share/b c.jpg"]
        images = ("Images", GLOB, "*.png")
        respond(PORTAL_CONNECTION, request["handle"], CHOSEN, chosen, images)
        self.assertTrue(
            self.wait_for(lambda: dialog.result() == QDialog.DialogCode.Accepted.value)
        )
        self.assertEqual(
            (
                dialog.selectedFiles(),
                dialog.selectedNameFilter(),
                dialog.directoryUrl(),
            ),
            (
                ["/usr/share/a.png", "/usr/share/b c.jpg"],
                "Images (*.png *.jpg)",
                QUrl("file:///usr/share"),
            ),
        )

    def test_save_request_reaches_portal(self) -> None:
        chooser = self.start_portal()
        dialog = QFileDialog(None, "Save the report", "/usr/share")
        dialog.setAcceptMode(QFileDialog.AcceptMode.AcceptSave)
        dialog.setMimeTypeFilters(["text/plain", "application/pdf"])
        dialog.selectFile("report.txt")
        request = self.open_dialog(chooser, dialog)

        options = request["options"]
        self.assertEqual(
            {
                "method": request["method"],
                "title": request["title"],
                "current_name": options["current_name"],
                "conditions": [conditions for _name, conditions in options["filters"]],
                "open only": sorted({"multiple", "directory"} & options.keys()),
            },
            {
                "method": "SaveFile",
                "title": "Save the report",
                "current_name": "report.txt",
                "conditions": [
                    [(MIME_TYPE, "text/plain")],
                    [(MIME_TYPE, "application/pdf")],
                ],
                "open only": [],
            },
        )

        respond(
            PORTAL_CONNECTION, request["handle"], CHOSEN, ["file:///tmp/report.txt"]
        )
        self.assertTrue(
            self.wait_for(lambda: dialog.result() == QDialog.DialogCode.Accepted.value)
        )
        self.assertEqual(dialog.selectedFiles(), ["/tmp/report.txt"])

    def test_foreign_response_is_refused(self) -> None:
        chooser = self.start_portal()
        dialog = QFileDialog()
        finished = []
        dialog.finished.connect(finished.append)
        request = self.open_dialog(chooser, dialog)

        # Any program on the bus can emit a signal at the request's path.
        QDBusConnection.connectToBus(QDBusConnection.BusType.SessionBus, "intruder")
        self.addCleanup(QDBusConnection.disconnectFromBus, "intruder")
        respond("intruder", request["handle"], CHOSEN, ["file:///etc/shadow"])
        bus_round_trip(QDBusConnection("intruder"))
        self.let_theme_hear()
        self.assertEqual((finished, dialog.selectedFiles()), ([], []))

        respond(PORTAL_CONNECTION, request["handle"], CANCELLED, [])
        self.assertTrue(self.wait_for(lambda: finished))
        self.assertEqual(
            (finished, dialog.selectedFiles()),
            ([QDialog.DialogCode.Rejected.value], []),
        )

    def test_closed_dialog_closes_request(self) -> None:
        chooser = self.start_portal()
        dialog = QFileDialog()
        self.open_dialog(chooser, dialog)
        dialog.reject()
        self.assertTrue(self.wait_for(lambda: chooser.requests[-1].closed))

    def test_vanished_portal_ends_dialog(self) -> None:
        chooser = self.start_portal()
        dialog = QFileDialog()
        finished = []
        dialog.finished.connect(finished.append)
        self.open_dialog(chooser, dialog)
        # A portal that crashes takes its chooser, and the answer, with it.
        QDBusConnection.disconnectFromBus(PORTAL_CONNECTION)
        self.assertTrue(self.wait_for(lambda: finished), "the dialog never ended")
        self.assertEqual(finished, [QDialog.DialogCode.Rejected.value])

    def test_directories_need_portal_version_three(self) -> None:
        chooser = self.start_portal(version=2)
        dialog = QFileDialog()
        self.addCleanup(dialog.deleteLater)
        dialog.setFileMode(QFileDialog.FileMode.Directory)
        dialog.open()
        self.let_theme_hear()
        self.assertEqual(chooser.calls, [])
        self.assertTrue(dialog.findChildren(QLineEdit), "Qt's own dialog has widgets")

    def test_directory_request_reaches_portal(self) -> None:
        chooser = self.start_portal()
        dialog = QFileDialog()
        dialog.setFileMode(QFileDialog.FileMode.Directory)
        request = self.open_dialog(chooser, dialog)
        self.assertEqual(
            (request["method"], request["options"]["directory"]), ("OpenFile", True)
        )


if __name__ == "__main__":
    main_on_private_bus()
