/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "breezesettings.h"

#include <QColor>
#include <QList>
#include <QPainterPath>
#include <QPoint>

namespace Big
{
//* One layer of the window frame's shadow.
struct FrameShadowLayer {
    QPoint offset;
    int radius = 0;
    QColor color;

    bool operator==(const FrameShadowLayer &other) const = default;
};

//* The frame's shadow as [ShadowStyle] sets it for an active or inactive
//* window; no layer for ShadowNone.
QList<FrameShadowLayer> frameShadowLayers(const InternalSettings &settings, bool active);

//* The title bar's outline: the top corners rounded by radius, the foot square.
QPainterPath titleBarShape(const QRectF &bar, qreal radius);

} // namespace Big
