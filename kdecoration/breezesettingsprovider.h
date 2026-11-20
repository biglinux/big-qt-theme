/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "breeze.h"
#include "breezesettings.h"

#include <KConfigWatcher>

#include <QObject>

namespace Big
{
//* The settings every window's frame shares: big-qt-themerc, read again on
//* reconfigure, and kdeglobals' animation factor, also followed as it changes;
//* notices of kwinrc's effect list.
class SettingsProvider : public QObject
{
    Q_OBJECT

public:
    static SettingsProvider *self();

    InternalSettingsPtr internalSettings() const
    {
        return m_settings;
    }

    //* a hover animation's length in milliseconds, 150 times kdeglobals' AnimationDurationFactor
    qreal animationDuration() const
    {
        return m_animationDuration;
    }

public Q_SLOTS:
    void reconfigure();

Q_SIGNALS:
    //* kwinrc's [Plugins] changed, which turns KWin's blur on or off
    void kwinPluginsChanged();

private:
    SettingsProvider();
    void readAnimationDuration();

    InternalSettingsPtr m_settings;
    KConfigWatcher::Ptr m_globals;
    KConfigWatcher::Ptr m_kwin;
    qreal m_animationDuration = 150;
};

} // namespace Big
