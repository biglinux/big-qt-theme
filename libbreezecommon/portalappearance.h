/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "bigqtthemecommon_export.h"

#include <QDBusMessage>
#include <QHash>
#include <QObject>

namespace Big
{
//* The settings portal's contrast and reduced motion, and its notice that the
//* icon theme changed, for the style and the decoration of one process.
//* Nothing here waits on the bus: both start at stock values and follow the
//* portal once it answers. Only signals from the portal's owner count.
class BIGQTTHEMECOMMON_EXPORT PortalAppearance : public QObject
{
    Q_OBJECT

public:
    //* the process's instance, made on first use on the main thread
    static PortalAppearance *self();

    bool highContrast() const
    {
        return m_highContrast;
    }

    bool reducedMotion() const
    {
        return m_reducedMotion;
    }

Q_SIGNALS:
    void highContrastChanged();
    void reducedMotionChanged();
    void iconThemeChanged();

private Q_SLOTS:
    void settingChanged(const QDBusMessage &message);

private:
    PortalAppearance();
    void readAppearance();
    void applyAppearance(const QString &key, const QVariant &value);

    //* the portal's unique bus name, the sender its signals carry
    QString m_portal;
    bool m_highContrast = false;
    bool m_reducedMotion = false;
    //* signals counted per appearance key, so a read answered after one is dropped
    QHash<QString, quint64> m_appearanceSignals;
};

} // namespace Big
