/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "bigqtthemecommon_export.h"
#include "breezesettings.h"

namespace Big
{
//* The title bar's opacity, 0 to 255, which the decoration's bar and the
//* style's tools area under it share. opaqueSurfaces is true under high
//* contrast and where nothing blurs behind windows.
BIGQTTHEMECOMMON_EXPORT int titleBarAlpha(const InternalSettings &settings, bool active, bool maximized, bool opaqueSurfaces);
}
