/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "bigqtthemecommon_export.h"

#include <KSharedConfig>

namespace Big
{
//* [KDE] AnimationDurationFactor of these globals, which scales every
//* animation: 0 to 10, and 1 where it is unset or not a finite number.
BIGQTTHEMECOMMON_EXPORT qreal animationDurationFactor(const KSharedConfig::Ptr &globals);
}
