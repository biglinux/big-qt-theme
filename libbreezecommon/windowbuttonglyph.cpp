/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "windowbuttonglyph.h"

#include <QIcon>
#include <QImage>
#include <QPainter>
#include <QPainterPath>

namespace Big
{
namespace
{
QString themeIconName(DecorationButtonType type, bool checked)
{
    switch (type) {
    case DecorationButtonType::Close:
        return QStringLiteral("window-close-symbolic");
    case DecorationButtonType::Maximize:
        return checked ? QStringLiteral("window-restore-symbolic") : QStringLiteral("window-maximize-symbolic");
    case DecorationButtonType::Minimize:
        return QStringLiteral("window-minimize-symbolic");
    case DecorationButtonType::OnAllDesktops:
        return checked ? QStringLiteral("window-unpin-symbolic") : QStringLiteral("window-pin-symbolic");
    case DecorationButtonType::KeepAbove:
        return QStringLiteral("window-keep-above-symbolic");
    case DecorationButtonType::KeepBelow:
        return QStringLiteral("window-keep-below-symbolic");
    case DecorationButtonType::Shade:
        return checked ? QStringLiteral("window-unshade-symbolic") : QStringLiteral("window-shade-symbolic");
    case DecorationButtonType::ContextHelp:
        return QStringLiteral("help-contextual-symbolic");
    case DecorationButtonType::ApplicationMenu:
        return QStringLiteral("open-menu-symbolic");
    case DecorationButtonType::ExcludeFromCapture:
        return QStringLiteral("view-private-symbolic");
    default:
        return QString();
    }
}

//* Breeze's glyphs, drawn in an 18 by 18 square inside a 20 by 20 box.
void paintBreezeGlyph(QPainter *painter, const QRectF &box, DecorationButtonType type, bool checked, const QColor &color)
{
    painter->translate(box.topLeft());
    painter->scale(box.width() / 20, box.height() / 20);
    painter->translate(1, 1);

    QPen pen(color);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::MiterJoin);
    pen.setWidthF(1.1 * qMax(qreal(1.0), 20 / box.width()));
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);

    switch (type) {
    case DecorationButtonType::Close:
        painter->drawLine(QPointF(5, 5), QPointF(13, 13));
        painter->drawLine(QPointF(13, 5), QPointF(5, 13));
        break;
    case DecorationButtonType::Maximize:
        if (checked) {
            pen.setJoinStyle(Qt::RoundJoin);
            painter->setPen(pen);
            painter->drawPolygon(QVector<QPointF>{QPointF(4, 9), QPointF(9, 4), QPointF(14, 9), QPointF(9, 14)});
        } else {
            painter->drawPolyline(QVector<QPointF>{QPointF(4, 11), QPointF(9, 6), QPointF(14, 11)});
        }
        break;
    case DecorationButtonType::Minimize:
        painter->drawPolyline(QVector<QPointF>{QPointF(4, 7), QPointF(9, 12), QPointF(14, 7)});
        break;
    case DecorationButtonType::OnAllDesktops:
        painter->setPen(Qt::NoPen);
        painter->setBrush(color);
        painter->drawPolygon(QVector<QPointF>{QPointF(6.5, 8.5), QPointF(12, 3), QPointF(15, 6), QPointF(9.5, 11.5)});
        painter->setPen(pen);
        painter->drawLine(QPointF(5.5, 7.5), QPointF(10.5, 12.5));
        painter->drawLine(QPointF(12, 6), QPointF(4.5, 13.5));
        break;
    case DecorationButtonType::Shade:
        painter->drawLine(QPointF(4, 5.5), QPointF(14, 5.5));
        if (checked) {
            painter->drawPolyline(QVector<QPointF>{QPointF(4, 8), QPointF(9, 13), QPointF(14, 8)});
        } else {
            painter->drawPolyline(QVector<QPointF>{QPointF(4, 13), QPointF(9, 8), QPointF(14, 13)});
        }
        break;
    case DecorationButtonType::KeepBelow:
        painter->drawPolyline(QVector<QPointF>{QPointF(4, 5), QPointF(9, 10), QPointF(14, 5)});
        painter->drawPolyline(QVector<QPointF>{QPointF(4, 9), QPointF(9, 14), QPointF(14, 9)});
        break;
    case DecorationButtonType::KeepAbove:
        painter->drawPolyline(QVector<QPointF>{QPointF(4, 9), QPointF(9, 4), QPointF(14, 9)});
        painter->drawPolyline(QVector<QPointF>{QPointF(4, 13), QPointF(9, 8), QPointF(14, 13)});
        break;
    case DecorationButtonType::ApplicationMenu:
        painter->drawRect(QRectF(3.5, 4.5, 11, 1));
        painter->drawRect(QRectF(3.5, 8.5, 11, 1));
        painter->drawRect(QRectF(3.5, 12.5, 11, 1));
        break;
    case DecorationButtonType::ContextHelp: {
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
}

void paintWindowButtonGlyph(QPainter *painter, const QRectF &box, DecorationButtonType type, bool checked, const QColor &color)
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    const QString name = themeIconName(type, checked);
    const QIcon icon = name.isEmpty() || !QIcon::hasThemeIcon(name) ? QIcon() : QIcon::fromTheme(name);
    if (!icon.isNull()) {
        // A symbolic icon is a mask: its own colours are replaced by color.
        const qreal ratio = painter->device() ? painter->device()->devicePixelRatioF() : 1.0;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        QImage mask = icon.pixmap(box.size().toSize(), ratio).toImage();
#else
        QImage mask = icon.pixmap((box.size() * ratio).toSize()).toImage();
#endif
        mask.setDevicePixelRatio(ratio);
        QPainter tinter(&mask);
        tinter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        tinter.fillRect(mask.rect(), color);
        tinter.end();
        painter->drawImage(box, mask);
    } else {
        paintBreezeGlyph(painter, box, type, checked, color);
    }
    painter->restore();
}
}
