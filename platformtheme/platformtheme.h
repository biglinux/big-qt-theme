/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <QtGlobal>

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
#include <QtThemeSupport/private/qgenericunixthemes_p.h>
#else
#include <private/qgenericunixtheme_p.h>
#endif

namespace Big
{
//* The `big` platform theme. Qt's generic Unix theme under it supplies what no
//* desktop setting decides: the tray icon and menu bar over D-Bus and the icon
//* search paths.
class PlatformTheme : public QGenericUnixTheme
{
};

}
