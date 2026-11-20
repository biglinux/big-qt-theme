/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "breezesettingsprovider.h"

#include <KConfigGroup>

#include <algorithm>
#include <cmath>

namespace Big
{
SettingsProvider *SettingsProvider::self()
{
    // Decorations are created and painted on KWin's main thread only.
    static SettingsProvider *provider = new SettingsProvider();
    return provider;
}

SettingsProvider::SettingsProvider()
    : m_settings(new InternalSettings())
    , m_globals(KConfigWatcher::create(KSharedConfig::openConfig(QStringLiteral("kdeglobals"))))
    // NoGlobals keeps this apart from KWin's own shared kwinrc, which the
    // watcher reparses on every notice.
    , m_kwin(KConfigWatcher::create(KSharedConfig::openConfig(QStringLiteral("kwinrc"), KConfig::NoGlobals)))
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
    connect(m_kwin.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == QLatin1String("Plugins")) {
            Q_EMIT kwinPluginsChanged();
        }
    });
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

} // namespace Big
