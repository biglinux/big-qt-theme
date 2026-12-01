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

#include <QDBusMessage>
#include <QObject>

namespace Big
{
//* The settings every window's frame shares: big-qt-themerc, read again on
//* reconfigure; kdeglobals' animation factor and the settings portal's
//* contrast, also followed as they change.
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

    //* whether the settings portal asks for high contrast
    bool highContrast() const
    {
        return m_highContrast;
    }

public Q_SLOTS:
    void reconfigure();

Q_SIGNALS:
    void highContrastChanged();

private Q_SLOTS:
    void portalContrastChanged(const QDBusMessage &message);

private:
    SettingsProvider();
    void readAnimationDuration();
    void followPortalContrast();
    void readPortalContrast();
    void setHighContrast(bool on);

    InternalSettingsPtr m_settings;
    KConfigWatcher::Ptr m_globals;
    qreal m_animationDuration = 150;
    //* the portal's unique bus name, the sender its signals carry
    QString m_portal;
    bool m_highContrast = false;
    //* counts the portal's contrast signals, so a read answered after one is dropped
    quint64 m_contrastSignals = 0;
};

} // namespace Big
