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

namespace Klassy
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

    QSizeF preferredSize() const
    {
        return m_preferredSize;
    }

private Q_SLOTS:
    void reconfigure();
    void updateAnimationState(bool hovered);

private:
    explicit Button(KDecoration3::DecorationButtonType type, Decoration *decoration, QObject *parent = nullptr);

    //* the theme's symbolic icon for this button, empty where it has none
    QIcon themeIcon() const;
    //* the button drawn as Breeze draws it, in a 20 by 20 box
    void drawFallbackIcon(QPainter *painter, const QRectF &box, const QColor &color) const;

    QVariantAnimation *m_animation;
    //* hover progress, 0 to 1
    qreal m_hover = 0;
    QSizeF m_preferredSize;
};

} // namespace Klassy
