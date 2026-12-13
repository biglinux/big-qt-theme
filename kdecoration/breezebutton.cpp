/*
 * SPDX-FileCopyrightText: 2014 Martin Gräßlin <mgraesslin@kde.org>
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "breezebutton.h"
#include "windowbuttonglyph.h"

#include <KDecoration3/DecoratedWindow>

#include <QPainter>
#include <QVariantAnimation>

namespace Big
{
// The common library has a DecorationButtonType of its own, a copy of
// KDecoration's in the same order.
using ButtonType = KDecoration3::DecorationButtonType;
static_assert(int(ButtonType::Menu) == int(DecorationButtonType::Menu));
static_assert(int(ButtonType::ApplicationMenu) == int(DecorationButtonType::ApplicationMenu));
static_assert(int(ButtonType::OnAllDesktops) == int(DecorationButtonType::OnAllDesktops));
static_assert(int(ButtonType::Minimize) == int(DecorationButtonType::Minimize));
static_assert(int(ButtonType::Maximize) == int(DecorationButtonType::Maximize));
static_assert(int(ButtonType::Close) == int(DecorationButtonType::Close));
static_assert(int(ButtonType::ContextHelp) == int(DecorationButtonType::ContextHelp));
static_assert(int(ButtonType::Shade) == int(DecorationButtonType::Shade));
static_assert(int(ButtonType::KeepBelow) == int(DecorationButtonType::KeepBelow));
static_assert(int(ButtonType::KeepAbove) == int(DecorationButtonType::KeepAbove));
static_assert(int(ButtonType::Custom) == int(DecorationButtonType::Custom));
static_assert(int(ButtonType::Spacer) == int(DecorationButtonType::Spacer));
static_assert(int(ButtonType::ExcludeFromCapture) == int(DecorationButtonType::ExcludeFromCapture));

namespace
{
// The circle's ink, as libadwaita and the Big compositor tint it.
constexpr qreal RestingTint = 0.10;
constexpr qreal HoverTint = 0.15;
constexpr qreal ActiveTint = 0.30;
// Each side of the circle, so a button is its circle and 5 pixels around.
constexpr qreal CircleMargin = 5;
}

Button::Button(ButtonType type, Decoration *decoration, QObject *parent)
    : DecorationButton(type, decoration, parent)
    , m_animation(new QVariantAnimation(this))
{
    // Start and end values must share a type, hence 0.0 and not 0.
    m_animation->setStartValue(0.0);
    m_animation->setEndValue(1.0);
    m_animation->setEasingCurve(QEasingCurve::InOutQuad);
    connect(m_animation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        m_hover = value.toReal();
        update();
    });

    // Only the menu button draws the window's icon.
    if (type == ButtonType::Menu) {
        connect(decoration->window(), &KDecoration3::DecoratedWindow::iconChanged, this, [this]() {
            update();
        });
    }
    connect(this, &KDecoration3::DecorationButton::hoveredChanged, this, &Button::updateAnimationState);
}

Button::Button(QObject *parent, const QVariantList &args)
    : Button(args.at(0).value<ButtonType>(), args.at(1).value<Decoration *>(), parent)
{
    setGeometry(QRectF(QPointF(0, 0), preferredSize()));
}

Button *Button::create(ButtonType type, KDecoration3::Decoration *decoration, QObject *parent)
{
    auto d = qobject_cast<Decoration *>(decoration);
    if (!d) {
        return nullptr;
    }

    auto button = new Button(type, d, parent);
    const auto c = d->window();
    switch (type) {
    case ButtonType::Close:
        button->setVisible(c->isCloseable());
        QObject::connect(c, &KDecoration3::DecoratedWindow::closeableChanged, button, &Button::setVisible);
        break;
    case ButtonType::Maximize:
        button->setVisible(c->isMaximizeable());
        QObject::connect(c, &KDecoration3::DecoratedWindow::maximizeableChanged, button, &Button::setVisible);
        break;
    case ButtonType::Minimize:
        button->setVisible(c->isMinimizeable());
        QObject::connect(c, &KDecoration3::DecoratedWindow::minimizeableChanged, button, &Button::setVisible);
        break;
    case ButtonType::ContextHelp:
        button->setVisible(c->providesContextHelp());
        QObject::connect(c, &KDecoration3::DecoratedWindow::providesContextHelpChanged, button, &Button::setVisible);
        break;
    case ButtonType::Shade:
        button->setVisible(c->isShadeable());
        QObject::connect(c, &KDecoration3::DecoratedWindow::shadeableChanged, button, &Button::setVisible);
        break;
    default:
        break;
    }
    return button;
}

QSizeF Button::preferredSize() const
{
    auto d = qobject_cast<Decoration *>(decoration());
    if (!d) {
        return QSizeF();
    }
    const bool integrated = d->internalSettings()->buttonShape() == InternalSettings::EnumButtonShape::ShapeIntegrated;
    // An integrated button is a slot of the bar, as wide as two of its sides
    // less a little: 36, 44 or 52 pixels for the three sizes.
    const qreal slot = integrated ? 2 * d->internalSettings()->buttonSize() - 4 : d->buttonCircle() + 2 * CircleMargin;
    const qreal width = type() == ButtonType::Spacer ? d->buttonCircle() / 2 : slot;
    return QSizeF(width, d->barHeight());
}

void Button::setEdgeReach(const QMarginsF &reach)
{
    m_edgeReach = reach;
    setGeometry(QRectF(QPointF(0, 0), preferredSize().grownBy(reach)));
}

void Button::updateAnimationState(bool hovered)
{
    auto d = qobject_cast<Decoration *>(decoration());
    if (!d || d->animationsDuration() <= 0) {
        // A hover animation started before animations were turned off would
        // overwrite m_hover.
        m_animation->stop();
        m_hover = hovered ? 1.0 : 0.0;
        update();
        return;
    }
    m_animation->setDirection(hovered ? QAbstractAnimation::Forward : QAbstractAnimation::Backward);
    if (m_animation->state() != QAbstractAnimation::Running) {
        m_animation->setDuration(d->animationsDuration());
        m_animation->start();
    }
}

void Button::paint(QPainter *painter, const QRectF &repaintRegion)
{
    Q_UNUSED(repaintRegion)
    auto d = qobject_cast<Decoration *>(decoration());
    if (!d || type() == ButtonType::Spacer) {
        return;
    }

    const QRectF box = geometry().marginsRemoved(m_edgeReach);
    const qreal circle = d->buttonCircle();
    const QRectF circleRect(box.center() - QPointF(circle / 2, circle / 2), QSizeF(circle, circle));

    if (type() == ButtonType::Menu) {
        d->window()->icon().paint(painter, circleRect.toRect());
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const bool toggledOn = isChecked() && type() != ButtonType::Maximize;
    const qreal tint = isPressed() || toggledOn ? ActiveTint : RestingTint + (HoverTint - RestingTint) * m_hover;
    QColor ink = d->fontColor();
    QColor fill = ink;
    fill.setAlphaF(ink.alphaF() * tint);
    painter->setPen(Qt::NoPen);
    painter->setBrush(fill);
    switch (d->internalSettings()->buttonShape()) {
    case InternalSettings::EnumButtonShape::ShapeSquare:
        painter->drawRoundedRect(circleRect, circle / 4, circle / 4);
        break;
    case InternalSettings::EnumButtonShape::ShapeIntegrated:
        // Nothing at rest; under the pointer the whole slot, top to bottom.
        if (isPressed() || toggledOn || m_hover > 0) {
            fill.setAlphaF(fill.alphaF() * (isPressed() || toggledOn ? 1.0 : m_hover));
            painter->setBrush(fill);
            // The outer slots meet the bar's rounded corners.
            painter->setClipPath(d->barShape(), Qt::IntersectClip);
            painter->drawRect(box);
        }
        break;
    case InternalSettings::EnumButtonShape::ShapeIcon:
        // The glyph alone at rest; the shape shows under the pointer.
        if (isPressed() || toggledOn || m_hover > 0) {
            fill.setAlphaF(fill.alphaF() * (isPressed() || toggledOn ? 1.0 : m_hover));
            painter->setBrush(fill);
            painter->drawRoundedRect(circleRect, circle / 4, circle / 4);
        }
        break;
    default:
        painter->drawEllipse(circleRect);
    }

    const qreal iconSize = d->buttonIcon();
    const QRectF iconRect(box.center() - QPointF(iconSize / 2, iconSize / 2), QSizeF(iconSize, iconSize));
    paintWindowButtonGlyph(painter, iconRect, static_cast<Big::DecorationButtonType>(type()), isChecked(), ink);
    painter->restore();
}

} // namespace Big
