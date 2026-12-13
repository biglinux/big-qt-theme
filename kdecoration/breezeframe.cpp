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
    // libadwaita's window shadow (_window.scss) is the Large size: an ambient
    // layer, a tight one under the edge and a one pixel ring; out of focus a
    // fainter ambient layer and the ring. The other sizes narrow or widen the
    // ambient blur.
    int ambient = active ? 14 : 10;
    switch (settings.shadowSize(active ? InternalSettings::EnumShadowSizeActive::Active : InternalSettings::EnumShadowSizeActive::Inactive)) {
    case Size::ShadowNone:
        return {};
    case Size::ShadowSmall:
        ambient = active ? 8 : 6;
        break;
    case Size::ShadowMedium:
        ambient = active ? 11 : 8;
        break;
    case Size::ShadowVeryLarge:
        ambient = active ? 20 : 14;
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
    QList<FrameShadowLayer> layers{FrameShadowLayer{QPoint(), ambient, tint(active ? 0.15 : 0.08), 5}};
    if (active) {
        layers.append(FrameShadowLayer{QPoint(), 5, tint(0.10), 2});
    }
    layers.append(FrameShadowLayer{QPoint(), 0, tint(0.05), 1});
    return layers;
}

QPainterPath titleBarShape(const QRectF &bar, qreal radius)
{
    QPainterPath shape;
    if (radius <= 0) {
        shape.addRect(bar);
        return shape;
    }
    shape.addRoundedRect(bar.adjusted(0, 0, 0, radius), radius, radius);
    QPainterPath foot;
    foot.addRect(bar);
    return shape.intersected(foot);
}

} // namespace Big
