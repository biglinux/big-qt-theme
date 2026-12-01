/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "animationfactor.h"

#include <KConfigGroup>

#include <algorithm>
#include <cmath>

namespace Big
{
qreal animationDurationFactor(const KSharedConfig::Ptr &globals)
{
    const qreal factor = KConfigGroup(globals, QStringLiteral("KDE")).readEntry("AnimationDurationFactor", 1.0);
    return std::isfinite(factor) ? std::clamp(factor, 0.0, 10.0) : 1.0;
}
}
