/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "portalappearance.h"

#include <QDBusConnection>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>

namespace Big
{
namespace
{
const QString PortalService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString PortalPath = QStringLiteral("/org/freedesktop/portal/desktop");
const QString PortalInterface = QStringLiteral("org.freedesktop.portal.Settings");
const QString AppearanceGroup = QStringLiteral("org.freedesktop.appearance");
const QString ContrastKey = QStringLiteral("contrast");
const QString ReducedMotionKey = QStringLiteral("reduced-motion");
const QString InterfaceGroup = QStringLiteral("org.gnome.desktop.interface");
const QString IconThemeKey = QStringLiteral("icon-theme");
}

PortalAppearance *PortalAppearance::self()
{
    static PortalAppearance *appearance = new PortalAppearance();
    return appearance;
}

PortalAppearance::PortalAppearance()
{
    // The portal may itself wait on KWin, or on the program asking. A connect
    // naming the portal's service would ask the bus for its owner and wait,
    // hence the owner asked here and the sender check in settingChanged.
    auto bus = QDBusConnection::sessionBus();
    bus.connect(QString(),
                PortalPath,
                PortalInterface,
                QStringLiteral("SettingChanged"),
                {AppearanceGroup},
                QString(),
                this,
                SLOT(settingChanged(QDBusMessage)));
    bus.connect(QString(),
                PortalPath,
                PortalInterface,
                QStringLiteral("SettingChanged"),
                {InterfaceGroup, IconThemeKey},
                QString(),
                this,
                SLOT(settingChanged(QDBusMessage)));

    // A portal that starts, or starts again, may hold other settings.
    auto owner = new QDBusServiceWatcher(PortalService, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(owner, &QDBusServiceWatcher::serviceOwnerChanged, this, [this](const QString &, const QString &, const QString &newOwner) {
        m_portal = newOwner;
        if (!newOwner.isEmpty()) {
            readAppearance();
        }
    });
    QDBusMessage ask = QDBusMessage::createMethodCall(QStringLiteral("org.freedesktop.DBus"),
                                                      QStringLiteral("/org/freedesktop/DBus"),
                                                      QStringLiteral("org.freedesktop.DBus"),
                                                      QStringLiteral("GetNameOwner"));
    ask << PortalService;
    auto call = new QDBusPendingCallWatcher(bus.asyncCall(ask), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        // With no owner yet, the service watcher reports the portal once it starts.
        const QDBusPendingReply<QString> reply = *call;
        if (!reply.isError()) {
            m_portal = reply.value();
        }
    });
    readAppearance();
}

void PortalAppearance::readAppearance()
{
    for (const QString &key : {ContrastKey, ReducedMotionKey}) {
        QDBusMessage read = QDBusMessage::createMethodCall(PortalService, PortalPath, PortalInterface, QStringLiteral("ReadOne"));
        read << AppearanceGroup << key;
        auto call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(read), this);
        const quint64 signalsBefore = m_appearanceSignals.value(key);
        connect(call, &QDBusPendingCallWatcher::finished, this, [this, key, signalsBefore](QDBusPendingCallWatcher *call) {
            call->deleteLater();
            const QDBusPendingReply<QDBusVariant> reply = *call;
            // No portal, or one without the key, leaves the stock value. The
            // portal does not order this reply against a later signal for the
            // key, which is newer.
            if (!reply.isError() && m_appearanceSignals.value(key) == signalsBefore) {
                applyAppearance(key, reply.value().variant());
            }
        });
    }
}

void PortalAppearance::settingChanged(const QDBusMessage &message)
{
    // Any client may send this signal; only the portal's counts.
    const QList<QVariant> arguments = message.arguments();
    if (message.service().isEmpty() || message.service() != m_portal || arguments.size() != 3) {
        return;
    }
    const QString group = arguments.at(0).toString();
    const QString key = arguments.at(1).toString();
    if (group == InterfaceGroup && key == IconThemeKey) {
        Q_EMIT iconThemeChanged();
    } else if (group == AppearanceGroup) {
        ++m_appearanceSignals[key];
        applyAppearance(key, qvariant_cast<QDBusVariant>(arguments.at(2)).variant());
    }
}

void PortalAppearance::applyAppearance(const QString &key, const QVariant &value)
{
    // Both are uint32 in the portal, 1 for on.
    const bool on = value.toUInt() == 1;
    if (key == ContrastKey && on != m_highContrast) {
        m_highContrast = on;
        Q_EMIT highContrastChanged();
    } else if (key == ReducedMotionKey && on != m_reducedMotion) {
        m_reducedMotion = on;
        Q_EMIT reducedMotionChanged();
    }
}

} // namespace Big
