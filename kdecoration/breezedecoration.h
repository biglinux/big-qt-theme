/*
 * SPDX-FileCopyrightText: 2014 Martin Gräßlin <mgraesslin@kde.org>
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#pragma once

#include "breeze.h"
#include "breezeframe.h"
#include "breezesettings.h"

#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/Decoration>
#include <KDecoration3/DecorationSettings>

namespace KDecoration3
{
class DecorationButtonGroup;
}

namespace Big
{
//* The window frame the Big compositor draws, for KWin: a bar with circle
//* buttons, rounded corners and no sides, coloured and lit as BigStyle says.
class Decoration : public KDecoration3::Decoration
{
    Q_OBJECT

public:
    explicit Decoration(QObject *parent = nullptr, const QVariantList &args = QVariantList());
    ~Decoration() override;

    void paint(QPainter *painter, const QRectF &repaintRegion) override;

    InternalSettingsPtr internalSettings() const
    {
        return m_internalSettings;
    }

    qreal animationsDuration() const;

    //* the bar's height, the line under it included
    qreal barHeight() const;
    //* the circle behind a button's icon, and the icon inside it
    qreal buttonCircle() const;
    qreal buttonIcon() const;

    QColor titleBarColor() const;
    //* the bar's outline, which its integrated buttons stay inside
    QPainterPath barShape() const;
    QColor fontColor() const;

    bool isMaximized() const
    {
        return window()->isMaximized();
    }

public Q_SLOTS:
    bool init() override;

private Q_SLOTS:
    void reconfigure();
    void recalculateBorders();
    void updateButtonsGeometry();
    void updateButtonsGeometryDelayed();
    void updateTitleBar();
    void updateTranslucency();
    void updateShadow();

private:
    QFont titleFont() const;
    QPair<QRectF, Qt::Alignment> captionRect() const;
    void createButtons();
    void paintTitleBar(QPainter *painter, const QRectF &repaintRegion);
    std::shared_ptr<KDecoration3::DecorationShadow> createShadowObject(const QList<FrameShadowLayer> &layers, qreal radius);
    //* the bar's opacity, 0 to 255, for the window's state
    int titleBarAlpha() const;
    bool isLeftEdge() const;
    bool isRightEdge() const;
    bool isBottomEdge() const;
    //* against any screen edge: maximized, or tiled to a half or a quarter
    bool isTiled() const;
    //* Whether the window spans the screen's height, where the bar keeps tight.
    bool isCompact() const;
    qreal barPad() const;

    InternalSettingsPtr m_internalSettings;
    KDecoration3::DecorationButtonGroup *m_leftButtons = nullptr;
    KDecoration3::DecorationButtonGroup *m_rightButtons = nullptr;
    qreal m_cornerRadius = 0;
    qreal m_barHeight = 0;
    //* whether the compositor blurs behind windows, read in updateTranslucency
    bool m_blurAvailable = true;
};

} // namespace Big
