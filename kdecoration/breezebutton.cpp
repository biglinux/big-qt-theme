/*
 * SPDX-FileCopyrightText: 2014 Martin Gräßlin <mgraesslin@kde.org>
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "breezebutton.h"

#include <KDecoration3/DecoratedWindow>
#include <KIconLoader>

#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>

namespace Klassy
{
// Klassy's common library has a DecorationButtonType of its own.
using ButtonType = KDecoration3::DecorationButtonType;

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

    connect(decoration->window(), &KDecoration3::DecoratedWindow::iconChanged, this, [this]() {
        update();
    });
    connect(decoration->settings().get(), &KDecoration3::DecorationSettings::reconfigured, this, &Button::reconfigure);
    connect(this, &KDecoration3::DecorationButton::hoveredChanged, this, &Button::updateAnimationState);

    reconfigure();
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

void Button::reconfigure()
{
    auto d = qobject_cast<Decoration *>(decoration());
    if (!d) {
        return;
    }
    const qreal height = d->barHeight();
    const qreal width = type() == ButtonType::Spacer ? d->buttonCircle() / 2 : d->buttonCircle() + 2 * CircleMargin;
    m_preferredSize = QSizeF(width, height);
    m_animation->setDuration(d->animationsDuration());
}

void Button::updateAnimationState(bool hovered)
{
    auto d = qobject_cast<Decoration *>(decoration());
    if (!d || d->animationsDuration() <= 0) {
        m_hover = hovered ? 1.0 : 0.0;
        update();
        return;
    }
    m_animation->setDirection(hovered ? QAbstractAnimation::Forward : QAbstractAnimation::Backward);
    if (m_animation->state() != QAbstractAnimation::Running) {
        m_animation->start();
    }
}

QIcon Button::themeIcon() const
{
    switch (type()) {
    case ButtonType::Close:
        return QIcon::fromTheme(QStringLiteral("window-close-symbolic"));
    case ButtonType::Maximize:
        return QIcon::fromTheme(isChecked() ? QStringLiteral("window-restore-symbolic") : QStringLiteral("window-maximize-symbolic"));
    case ButtonType::Minimize:
        return QIcon::fromTheme(QStringLiteral("window-minimize-symbolic"));
    case ButtonType::OnAllDesktops:
        return QIcon::fromTheme(isChecked() ? QStringLiteral("window-unpin-symbolic") : QStringLiteral("window-pin-symbolic"));
    case ButtonType::KeepAbove:
        return QIcon::fromTheme(QStringLiteral("window-keep-above-symbolic"));
    case ButtonType::KeepBelow:
        return QIcon::fromTheme(QStringLiteral("window-keep-below-symbolic"));
    case ButtonType::Shade:
        return QIcon::fromTheme(isChecked() ? QStringLiteral("window-unshade-symbolic") : QStringLiteral("window-shade-symbolic"));
    case ButtonType::ContextHelp:
        return QIcon::fromTheme(QStringLiteral("help-contextual-symbolic"));
    case ButtonType::ApplicationMenu:
        return QIcon::fromTheme(QStringLiteral("open-menu-symbolic"));
    case ButtonType::ExcludeFromCapture:
        return QIcon::fromTheme(QStringLiteral("view-private-symbolic"));
    default:
        return QIcon();
    }
}

void Button::paint(QPainter *painter, const QRectF &repaintRegion)
{
    Q_UNUSED(repaintRegion)
    auto d = qobject_cast<Decoration *>(decoration());
    if (!d || type() == ButtonType::Spacer) {
        return;
    }

    const QRectF box = geometry();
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
    painter->drawEllipse(circleRect);

    const qreal iconSize = d->buttonIcon();
    const QRectF iconRect(box.center() - QPointF(iconSize / 2, iconSize / 2), QSizeF(iconSize, iconSize));
    const QIcon icon = themeIcon();
    if (!icon.isNull()) {
        // A symbolic icon is a mask: its own colours are replaced by the title's.
        const qreal ratio = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
        QImage mask = icon.pixmap(iconRect.size().toSize(), ratio).toImage();
        mask.setDevicePixelRatio(ratio);
        QPainter tinter(&mask);
        tinter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tinter.fillRect(mask.rect(), ink);
        tinter.end();
        painter->drawImage(iconRect, mask);
    } else {
        drawFallbackIcon(painter, iconRect, ink);
    }
    painter->restore();
}

void Button::drawFallbackIcon(QPainter *painter, const QRectF &box, const QColor &color) const
{
    // Breeze's glyphs, drawn in an 18 by 18 square inside a 20 by 20 box.
    painter->translate(box.topLeft());
    painter->scale(box.width() / 20, box.height() / 20);
    painter->translate(1, 1);

    QPen pen(color);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::MiterJoin);
    pen.setWidthF(1.1 * qMax(qreal(1.0), 20 / box.width()));
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);

    switch (type()) {
    case ButtonType::Close:
        painter->drawLine(QPointF(5, 5), QPointF(13, 13));
        painter->drawLine(QPointF(13, 5), QPointF(5, 13));
        break;
    case ButtonType::Maximize:
        if (isChecked()) {
            pen.setJoinStyle(Qt::RoundJoin);
            painter->setPen(pen);
            painter->drawPolygon(QVector<QPointF>{QPointF(4, 9), QPointF(9, 4), QPointF(14, 9), QPointF(9, 14)});
        } else {
            painter->drawPolyline(QVector<QPointF>{QPointF(4, 11), QPointF(9, 6), QPointF(14, 11)});
        }
        break;
    case ButtonType::Minimize:
        painter->drawPolyline(QVector<QPointF>{QPointF(4, 7), QPointF(9, 12), QPointF(14, 7)});
        break;
    case ButtonType::OnAllDesktops:
        painter->setPen(Qt::NoPen);
        painter->setBrush(color);
        painter->drawPolygon(QVector<QPointF>{QPointF(6.5, 8.5), QPointF(12, 3), QPointF(15, 6), QPointF(9.5, 11.5)});
        painter->setPen(pen);
        painter->drawLine(QPointF(5.5, 7.5), QPointF(10.5, 12.5));
        painter->drawLine(QPointF(12, 6), QPointF(4.5, 13.5));
        break;
    case ButtonType::Shade:
        painter->drawLine(QPointF(4, 5.5), QPointF(14, 5.5));
        if (isChecked()) {
            painter->drawPolyline(QVector<QPointF>{QPointF(4, 8), QPointF(9, 13), QPointF(14, 8)});
        } else {
            painter->drawPolyline(QVector<QPointF>{QPointF(4, 13), QPointF(9, 8), QPointF(14, 13)});
        }
        break;
    case ButtonType::KeepBelow:
        painter->drawPolyline(QVector<QPointF>{QPointF(4, 5), QPointF(9, 10), QPointF(14, 5)});
        painter->drawPolyline(QVector<QPointF>{QPointF(4, 9), QPointF(9, 14), QPointF(14, 9)});
        break;
    case ButtonType::KeepAbove:
        painter->drawPolyline(QVector<QPointF>{QPointF(4, 9), QPointF(9, 4), QPointF(14, 9)});
        painter->drawPolyline(QVector<QPointF>{QPointF(4, 13), QPointF(9, 8), QPointF(14, 13)});
        break;
    case ButtonType::ApplicationMenu:
        painter->drawRect(QRectF(3.5, 4.5, 11, 1));
        painter->drawRect(QRectF(3.5, 8.5, 11, 1));
        painter->drawRect(QRectF(3.5, 12.5, 11, 1));
        break;
    case ButtonType::ContextHelp: {
        QPainterPath path;
        path.moveTo(5, 6);
        path.arcTo(QRectF(5, 3.5, 8, 5), 180, -180);
        path.cubicTo(QPointF(12.5, 9.5), QPointF(9, 7.5), QPointF(9, 11.5));
        painter->drawPath(path);
        painter->drawRect(QRectF(9, 15, 0.5, 0.5));
        break;
    }
    default:
        break;
    }
}

} // namespace Klassy
