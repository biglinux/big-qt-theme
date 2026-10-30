/*
 * SPDX-FileCopyrightText: 2023 Paul A McAuley <kde@paulmcauley.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "breeze.h"

namespace Big
{

QString longVersion()
{
    QString version;

    version = QString(BIG_QT_THEME_VERSION);
#if BIG_QT_THEME_GIT_MASTER
    version += ".git";
#endif
    return version;
}

}
