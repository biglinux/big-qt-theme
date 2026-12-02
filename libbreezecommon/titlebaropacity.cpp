/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "titlebaropacity.h"

namespace Big
{
int titleBarAlpha(const InternalSettings &settings, bool active, bool maximized, bool opaqueSurfaces)
{
    if (opaqueSurfaces) {
        return 255;
    }
    // A maximized window drawn opaque wears an opaque bar; one that shows the
    // desktop shows it through its bar too.
    if (maximized && settings.opaqueMaximizedTitleBars() && settings.windowOpacity() >= 100) {
        return 255;
    }
    const int percent = active ? settings.titleBarOpacityActive() : settings.titleBarOpacityInactive();
    return percent * 255 / 100;
}
}
