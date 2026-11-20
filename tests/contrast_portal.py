# SPDX-FileCopyrightText: 2026 BigLinux Team
# SPDX-License-Identifier: GPL-2.0-or-later

"""Answer for the settings portal with high contrast on, while a command runs.

Usage: contrast_portal.py COMMAND [ARGUMENT...]; exits with the command's status.
"""

from __future__ import annotations

import sys

from PyQt6.QtCore import (
    QCoreApplication,
    QMetaType,
    QObject,
    QProcess,
    pyqtClassInfo,
    pyqtSlot,
)
from PyQt6.QtDBus import (
    QDBusAbstractAdaptor,
    QDBusArgument,
    QDBusConnection,
    QDBusMessage,
    QDBusVariant,
)


@pyqtClassInfo("D-Bus Interface", "org.freedesktop.portal.Settings")
class PortalSettings(QDBusAbstractAdaptor):
    @pyqtSlot(str, str, QDBusMessage)
    def ReadOne(self, namespace: str, key: str, message: QDBusMessage) -> None:  # noqa: N802
        message.setDelayedReply(True)
        if (namespace, key) == ("org.freedesktop.appearance", "contrast"):
            # The portal's contrast is a uint32, 1 for high contrast.
            contrast = QDBusArgument(1, QMetaType.Type.UInt.value)
            reply = message.createReply([QDBusVariant(contrast)])
        else:
            reply = message.createErrorReply(
                "org.freedesktop.portal.Error.NotFound", f"{namespace} {key}"
            )
        QDBusConnection.sessionBus().send(reply)


def main() -> int:
    application = QCoreApplication(sys.argv)
    bus = QDBusConnection.sessionBus()
    portal = QObject()
    PortalSettings(portal)
    exported = bus.registerObject(
        "/org/freedesktop/portal/desktop",
        portal,
        QDBusConnection.RegisterOption.ExportAdaptors,
    )
    if not exported or not bus.registerService("org.freedesktop.portal.Desktop"):
        raise SystemExit(f"cannot serve the portal: {bus.lastError().message()}")

    def finished(code: int, status: QProcess.ExitStatus) -> None:
        crashed = status == QProcess.ExitStatus.CrashExit
        application.exit(1 if crashed else code)

    def failed(error: QProcess.ProcessError) -> None:
        if error == QProcess.ProcessError.FailedToStart:
            application.exit(127)

    command = QProcess()
    command.setProcessChannelMode(QProcess.ProcessChannelMode.ForwardedChannels)
    command.finished.connect(finished)
    command.errorOccurred.connect(failed)
    command.start(sys.argv[1], sys.argv[2:])
    return application.exec()


if __name__ == "__main__":
    raise SystemExit(main())
