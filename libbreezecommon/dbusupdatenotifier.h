/*
 * SPDX-FileCopyrightText: 2024 Paul A McAuley <kde@paulmcauley.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "bigqtthemecommon_export.h"
#include "breeze.h"
#include <QDBusVariant>
#include <QString>

namespace Big
{

class BIGQTTHEMECOMMON_EXPORT DBusUpdateNotifier : public QObject
{
    Q_OBJECT

public:
    DBusUpdateNotifier();

public Q_SLOTS:
    void onWindowDecorationSettingsUpdate();
    void onSystemSettingUpdate(QString, QString, QDBusVariant);
    void onAppletSettingsUpdate();

Q_SIGNALS:
    void decorationSettingsUpdate(QByteArray uuid);
    void systemColorSchemeUpdate(QByteArray uuid);
    void systemIconsUpdate();
    void appletSettingsUpdate(QByteArray uuid);
};

extern DBusUpdateNotifier BIGQTTHEMECOMMON_EXPORT g_dBusUpdateNotifier;
}
