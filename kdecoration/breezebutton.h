/*
 * SPDX-FileCopyrightText: 2014 Martin Gräßlin <mgraesslin@kde.org>
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "breezedecoration.h"

#include <KDecoration3/DecorationButton>

class QVariantAnimation;

namespace Big
{
//* A title bar button: the window's icon for the menu, otherwise a symbolic
//* icon on a faint circle that darkens with hover and press.
class Button : public KDecoration3::DecorationButton
{
    Q_OBJECT

public:
    //* constructor for the KDecoration3 plugin factory
    explicit Button(QObject *parent, const QVariantList &args);

    static Button *create(KDecoration3::DecorationButtonType type, KDecoration3::Decoration *decoration, QObject *parent);

    void paint(QPainter *painter, const QRectF &repaintRegion) override;

    //* the button's slot in the bar, as tall as the bar
    QSizeF preferredSize() const;

    //* Sizes the button to its slot grown by @p reach, room it takes
    //* beyond the slot without moving what it draws.
    void setEdgeReach(const QMarginsF &reach);

private Q_SLOTS:
    void updateAnimationState(bool hovered);

private:
    explicit Button(KDecoration3::DecorationButtonType type, Decoration *decoration, QObject *parent = nullptr);

    QVariantAnimation *m_animation;
    //* hover progress, 0 to 1
    qreal m_hover = 0;
    QMarginsF m_edgeReach;
};

} // namespace Big
