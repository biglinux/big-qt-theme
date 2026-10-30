/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "breezesettingsprovider.h"

namespace Klassy
{
SettingsProvider *SettingsProvider::self()
{
    // Decorations are created and painted on KWin's main thread only.
    static SettingsProvider *provider = new SettingsProvider();
    return provider;
}

SettingsProvider::SettingsProvider()
    : m_settings(new InternalSettings())
{
    m_settings->load();
}

void SettingsProvider::reconfigure()
{
    m_settings->load();
}

} // namespace Klassy
