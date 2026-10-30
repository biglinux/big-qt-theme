/*
 * SPDX-FileCopyrightText: 2024 Paul A McAuley <kde@paulmcauley.com>
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "bigqtthemecommon_export.h"
#include "breeze.h"

#include <QPainterPath>

namespace Big
{

/**
 * @brief Functions to manipulate geometry within Klassy
 *        To be used as common code base across both kdecoration and kstyle.
 */
class BIGQTTHEMECOMMON_EXPORT GeometryTools
{
public:
    static QPainterPath roundedPath(const QRectF &rect, Corners corners, qreal radius, Sides sides = AllSides, qreal penProtrusion = 0);
};

}
