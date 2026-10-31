/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "bigqtthemecommon_export.h"
#include "breeze.h"

#include <QColor>
#include <QRectF>

class QPainter;

namespace Big
{
//* A window button's glyph in color, filling box: the icon theme's symbolic
//* icon for the button, or Breeze's glyph where the theme has none. A checked
//* maximize button is a restore button.
BIGQTTHEMECOMMON_EXPORT void paintWindowButtonGlyph(QPainter *painter, const QRectF &box, DecorationButtonType type, bool checked, const QColor &color);
}
