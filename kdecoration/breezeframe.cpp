/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "breezeframe.h"

namespace Big
{
QList<FrameShadowLayer> frameShadowLayers(const InternalSettings &settings, bool active)
{
    using Size = InternalSettings::EnumShadowSize;
    // libadwaita's window shadow is the Large size: a wide ambient layer and
    // a tight one under the edge. The other sizes widen or narrow the first.
    QPoint ambientOffset(0, 4);
    int ambientRadius = 20;
    switch (settings.shadowSize(active ? InternalSettings::EnumShadowSizeActive::Active : InternalSettings::EnumShadowSizeActive::Inactive)) {
    case Size::ShadowNone:
        return {};
    case Size::ShadowSmall:
        ambientOffset = QPoint(0, 2);
        ambientRadius = 12;
        break;
    case Size::ShadowMedium:
        ambientOffset = QPoint(0, 3);
        ambientRadius = 16;
        break;
    case Size::ShadowVeryLarge:
        ambientOffset = QPoint(0, 5);
        ambientRadius = 24;
        break;
    default:
        break;
    }

    const int strength =
        settings.shadowStrength(active ? InternalSettings::EnumShadowStrengthActive::Active : InternalSettings::EnumShadowStrengthActive::Inactive);
    const QColor base = settings.shadowColor(active ? InternalSettings::EnumShadowColorActive::Active : InternalSettings::EnumShadowColorActive::Inactive);
    auto tint = [&](qreal opacity) {
        QColor color = base;
        color.setAlphaF(opacity * strength / 255.0);
        return color;
    };
    return {
        FrameShadowLayer{ambientOffset, ambientRadius, tint(0.24)},
        FrameShadowLayer{QPoint(0, 1), 4, tint(0.20)},
    };
}

} // namespace Big
