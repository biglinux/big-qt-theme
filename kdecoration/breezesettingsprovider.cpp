/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "breezesettingsprovider.h"

#include <KConfigGroup>

#include <QDBusConnection>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>

#include <algorithm>
#include <cmath>

namespace Big
{
namespace
{
const QString PortalService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString PortalPath = QStringLiteral("/org/freedesktop/portal/desktop");
const QString PortalInterface = QStringLiteral("org.freedesktop.portal.Settings");
const QString AppearanceGroup = QStringLiteral("org.freedesktop.appearance");
const QString ContrastKey = QStringLiteral("contrast");
}

SettingsProvider *SettingsProvider::self()
{
    // Decorations are created and painted on KWin's main thread only.
    static SettingsProvider *provider = new SettingsProvider();
    return provider;
}

SettingsProvider::SettingsProvider()
    : m_settings(new InternalSettings())
    , m_globals(KConfigWatcher::create(KSharedConfig::openConfig(QStringLiteral("kdeglobals"))))
{
    m_settings->load();
    readAnimationDuration();
    // A writer that notifies, as System Settings does, reaches the frames at
    // once; any other when KWin reconfigures.
    connect(m_globals.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group, const QByteArrayList &names) {
        if (group.name() == QLatin1String("KDE") && names.contains("AnimationDurationFactor")) {
            readAnimationDuration();
        }
    });
    followPortalContrast();
}

void SettingsProvider::followPortalContrast()
{
    // The portal may itself wait on KWin, so nothing here waits on the bus:
    // frames start in stock contrast and follow the portal once it answers.
    // A connect naming the portal's service would ask the bus for its owner
    // and wait, hence the owner asked here and the sender check in
    // portalContrastChanged.
    auto bus = QDBusConnection::sessionBus();
    bus.connect(QString(),
                PortalPath,
                PortalInterface,
                QStringLiteral("SettingChanged"),
                {AppearanceGroup, ContrastKey},
                QString(),
                this,
                SLOT(portalContrastChanged(QDBusMessage)));
    // A portal that starts, or starts again, may hold another contrast.
    auto owner = new QDBusServiceWatcher(PortalService, bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(owner, &QDBusServiceWatcher::serviceOwnerChanged, this, [this](const QString &, const QString &, const QString &newOwner) {
        m_portal = newOwner;
        if (!newOwner.isEmpty()) {
            readPortalContrast();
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
    readPortalContrast();
}

void SettingsProvider::reconfigure()
{
    m_settings->load();
    m_globals->config()->reparseConfiguration();
    readAnimationDuration();
}

void SettingsProvider::readAnimationDuration()
{
    const KConfigGroup kde(m_globals->config(), QStringLiteral("KDE"));
    const qreal factor = kde.readEntry("AnimationDurationFactor", 1.0);
    m_animationDuration = std::isfinite(factor) ? 150 * std::clamp(factor, 0.0, 10.0) : 150;
}

void SettingsProvider::readPortalContrast()
{
    QDBusMessage read = QDBusMessage::createMethodCall(PortalService, PortalPath, PortalInterface, QStringLiteral("ReadOne"));
    read << AppearanceGroup << ContrastKey;
    auto call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(read), this);
    const quint64 signalsBefore = m_contrastSignals;
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, signalsBefore](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        const QDBusPendingReply<QDBusVariant> reply = *call;
        // No portal, or one without the key, means stock contrast. A change
        // signalled meanwhile is newer than this answer.
        if (reply.isError() || m_contrastSignals != signalsBefore) {
            return;
        }
        setHighContrast(reply.value().variant().toUInt() == 1);
    });
}

void SettingsProvider::portalContrastChanged(const QDBusMessage &message)
{
    // Any client may send this signal; only the portal's counts.
    const QList<QVariant> arguments = message.arguments();
    if (message.service() != m_portal || arguments.size() != 3) {
        return;
    }
    ++m_contrastSignals;
    setHighContrast(qvariant_cast<QDBusVariant>(arguments.at(2)).variant().toUInt() == 1);
}

void SettingsProvider::setHighContrast(bool on)
{
    if (m_highContrast == on) {
        return;
    }
    m_highContrast = on;
    Q_EMIT highContrastChanged();
}

} // namespace Big
