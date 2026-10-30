/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "breeze.h"
#include "breezesettings.h"

#include <QObject>

namespace Klassy
{
//* The settings every window's frame shares, read once and again on reconfigure.
class SettingsProvider : public QObject
{
    Q_OBJECT

public:
    static SettingsProvider *self();

    InternalSettingsPtr internalSettings() const
    {
        return m_settings;
    }

public Q_SLOTS:
    void reconfigure();

private:
    SettingsProvider();

    InternalSettingsPtr m_settings;
};

} // namespace Klassy
