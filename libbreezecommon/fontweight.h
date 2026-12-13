/*
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include <QFont>

namespace Big
{
//* @p font at @p weight. A style name, which KDE's font settings carry
//* ("Medium"), outranks the weight when Qt matches a face, so it is dropped.
inline QFont withWeight(QFont font, QFont::Weight weight)
{
    font.setStyleName(QString());
    font.setWeight(weight);
    return font;
}
}
