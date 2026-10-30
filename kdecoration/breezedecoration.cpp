/*
 * SPDX-FileCopyrightText: 2014 Martin Gräßlin <mgraesslin@kde.org>
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2018 Vlad Zahorodnii <vlad.zahorodnii@kde.org>
 * SPDX-FileCopyrightText: 2026 BigLinux Team
 *
 * SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
 */

#include "breezedecoration.h"

#include "breezeboxshadowrenderer.h"
#include "breezebutton.h"
#include "breezesettingsprovider.h"

#include <KDecoration3/DecorationButtonGroup>
#include <KDecoration3/DecorationShadow>
#include <KDecoration3/ScaleHelpers>

#include <KColorUtils>
#include <KConfigGroup>
#include <KPluginFactory>
#include <KSharedConfig>

#include <QDBusConnection>
#include <QPainter>
#include <QTimer>

K_PLUGIN_FACTORY_WITH_JSON(KlassyDecoFactory, "breeze.json", registerPlugin<Klassy::Decoration>(); registerPlugin<Klassy::Button>();)

namespace Klassy
{
using KDecoration3::ColorGroup;
using KDecoration3::ColorRole;

namespace
{
// The bar as the Big compositor draws it, in logical pixels.
constexpr qreal BarHeight = 28;
// Between two buttons, and between the bar's end and its outer button.
constexpr qreal ButtonGap = 3;
constexpr qreal BarPad = 5;
// Between the title and the buttons beside it.
constexpr qreal TitleGap = 6;
// Room the pointer has to resize a frame with no sides.
constexpr qreal ResizeReach = 6;

// libadwaita's window shadow, two layers: a wide ambient one and a tight one
// under the edge. A window in the background casts half of it.
struct ShadowLayer {
    QPoint offset;
    int radius;
    qreal opacity;
};
constexpr ShadowLayer AmbientShadow{QPoint(0, 4), 20, 0.24};
constexpr ShadowLayer ContactShadow{QPoint(0, 1), 4, 0.20};
constexpr qreal InactiveShadow = 0.5;
constexpr int ShadowOverlap = 4;

std::shared_ptr<KDecoration3::DecorationShadow> g_shadow;
std::shared_ptr<KDecoration3::DecorationShadow> g_shadowInactive;
qreal g_shadowRadius = -1;
int g_decorationCount = 0;
}

Decoration::Decoration(QObject *parent, const QVariantList &args)
    : KDecoration3::Decoration(parent, args)
{
    g_decorationCount++;
}

Decoration::~Decoration()
{
    if (--g_decorationCount == 0) {
        g_shadow.reset();
        g_shadowInactive.reset();
    }
}

qreal Decoration::barHeight() const
{
    // A title in a large font gets a taller bar rather than a clipped one.
    const qreal text = QFontMetricsF(settings()->font()).height() + 2 * BarPad;
    return KDecoration3::snapToPixelGrid(std::max(BarHeight, text), window()->nextScale());
}

qreal Decoration::buttonCircle() const
{
    return std::clamp(barHeight() - 8, qreal(12), qreal(24));
}

qreal Decoration::buttonIcon() const
{
    return std::round(buttonCircle() * 2 / 3);
}

int Decoration::titleBarAlpha() const
{
    if (isMaximized() && m_internalSettings->opaqueMaximizedTitleBars()) {
        return 255;
    }
    const int percent = window()->isActive() ? m_internalSettings->titleBarOpacityActive() : m_internalSettings->titleBarOpacityInactive();
    return std::clamp(percent, 0, 100) * 255 / 100;
}

QColor Decoration::titleBarColor() const
{
    QColor color = window()->color(window()->isActive() ? ColorGroup::Active : ColorGroup::Inactive, ColorRole::TitleBar);
    color.setAlpha(titleBarAlpha());
    return color;
}

QColor Decoration::fontColor() const
{
    return window()->color(window()->isActive() ? ColorGroup::Active : ColorGroup::Inactive, ColorRole::Foreground);
}

bool Decoration::isLeftEdge() const
{
    return window()->isMaximizedHorizontally() || window()->adjacentScreenEdges().testFlag(Qt::LeftEdge);
}

bool Decoration::isRightEdge() const
{
    return window()->isMaximizedHorizontally() || window()->adjacentScreenEdges().testFlag(Qt::RightEdge);
}

bool Decoration::isBottomEdge() const
{
    return window()->isMaximizedVertically() || window()->adjacentScreenEdges().testFlag(Qt::BottomEdge);
}

bool Decoration::init()
{
    // BigStyle announces its changes the way KDE's own settings do.
    QDBusConnection::sessionBus().connect(QString(),
                                          QStringLiteral("/KGlobalSettings"),
                                          QStringLiteral("org.kde.KGlobalSettings"),
                                          QStringLiteral("notifyChange"),
                                          this,
                                          SLOT(reconfigure()));

    reconfigure();
    updateTitleBar();

    auto s = settings();
    connect(s.get(), &KDecoration3::DecorationSettings::fontChanged, this, &Decoration::recalculateBorders);
    connect(s.get(), &KDecoration3::DecorationSettings::decorationButtonsLeftChanged, this, &Decoration::updateButtonsGeometryDelayed);
    connect(s.get(), &KDecoration3::DecorationSettings::decorationButtonsRightChanged, this, &Decoration::updateButtonsGeometryDelayed);
    connect(s.get(), &KDecoration3::DecorationSettings::reconfigured, SettingsProvider::self(), &SettingsProvider::reconfigure, Qt::UniqueConnection);
    connect(s.get(), &KDecoration3::DecorationSettings::reconfigured, this, &Decoration::reconfigure);
    connect(s.get(), &KDecoration3::DecorationSettings::reconfigured, this, &Decoration::updateButtonsGeometryDelayed);

    auto c = window();
    connect(c, &KDecoration3::DecoratedWindow::activeChanged, this, [this]() {
        recalculateBorders();
        updateTranslucency();
        updateShadow();
        update();
    });
    connect(c, &KDecoration3::DecoratedWindow::captionChanged, this, [this]() {
        update(titleBar());
    });
    connect(c, &KDecoration3::DecoratedWindow::adjacentScreenEdgesChanged, this, &Decoration::recalculateBorders);
    connect(c, &KDecoration3::DecoratedWindow::maximizedHorizontallyChanged, this, &Decoration::recalculateBorders);
    connect(c, &KDecoration3::DecoratedWindow::maximizedVerticallyChanged, this, &Decoration::recalculateBorders);
    connect(c, &KDecoration3::DecoratedWindow::shadedChanged, this, &Decoration::recalculateBorders);
    connect(c, &KDecoration3::DecoratedWindow::maximizedChanged, this, &Decoration::updateTranslucency);
    connect(c, &KDecoration3::DecoratedWindow::widthChanged, this, &Decoration::updateTitleBar);
    connect(c, &KDecoration3::DecoratedWindow::widthChanged, this, &Decoration::updateButtonsGeometry);
    connect(c, &KDecoration3::DecoratedWindow::maximizedChanged, this, &Decoration::updateButtonsGeometry);
    connect(c, &KDecoration3::DecoratedWindow::nextScaleChanged, this, &Decoration::recalculateBorders);
    connect(this, &KDecoration3::Decoration::bordersChanged, this, &Decoration::updateTitleBar);

    createButtons();
    updateShadow();
    return true;
}

void Decoration::reconfigure()
{
    m_internalSettings = SettingsProvider::self()->internalSettings();
    m_cornerRadius = m_internalSettings->windowCornerRadius();

    const KConfigGroup kde(KSharedConfig::openConfig(), QStringLiteral("KDE"));
    m_animationDuration = 150 * kde.readEntry("AnimationDurationFactor", 1.0);

    recalculateBorders();
    updateTranslucency();
    updateShadow();
    update();
}

void Decoration::recalculateBorders()
{
    const qreal scale = window()->nextScale();
    setBorders(QMarginsF(0, barHeight(), 0, 0));

    // A frame with no sides still resizes from where its sides would be.
    const qreal reach = KDecoration3::snapToPixelGrid(ResizeReach, scale);
    setResizeOnlyBorders(QMarginsF(isLeftEdge() ? 0 : reach, 0, isRightEdge() ? 0 : reach, isBottomEdge() ? 0 : reach));

    // The top corners round with the bar; the bottom ones too, since there
    // are no sides, unless the window meets the screen's edge there.
    const qreal radius = isMaximized() ? 0 : KDecoration3::snapToPixelGrid(m_cornerRadius, scale);
    const qreal bottomLeft = isBottomEdge() || isLeftEdge() ? 0 : radius;
    const qreal bottomRight = isBottomEdge() || isRightEdge() ? 0 : radius;
    const KDecoration3::BorderRadius corners(radius, radius, bottomRight, bottomLeft);
    setBorderRadius(corners);

    const int state = window()->isActive() ? InternalSettings::EnumWindowOutlineStyleActive::Active : InternalSettings::EnumWindowOutlineStyleActive::Inactive;
    if (isMaximized() || m_internalSettings->windowOutlineStyle(state) != InternalSettings::EnumWindowOutlineStyle::WindowOutlineCustomColor) {
        setBorderOutline(KDecoration3::BorderOutline());
    } else {
        QColor color = m_internalSettings->windowOutlineCustomColor(state);
        color.setAlphaF(std::clamp(m_internalSettings->windowOutlineCustomColorOpacity(state), 0, 100) / 100.0);
        const qreal thickness = std::max(KDecoration3::pixelSize(scale), KDecoration3::snapToPixelGrid(m_internalSettings->windowOutlineThickness(), scale));
        setBorderOutline(KDecoration3::BorderOutline(thickness, color, corners));
    }
    updateShadow();
}

void Decoration::updateTitleBar()
{
    setTitleBar(QRectF(0, 0, size().width(), borderTop()));
}

void Decoration::updateTranslucency()
{
    const bool translucent = titleBarAlpha() < 255;
    // Rounded corners let the desktop through even on an opaque bar.
    setOpaque(!translucent && isMaximized());
    if (translucent && m_internalSettings->blurTransparentTitleBars()) {
        setBlurRegion(QRegion(QRectF(0, 0, size().width(), borderTop()).toAlignedRect()));
    } else {
        setBlurRegion(QRegion());
    }
}

void Decoration::createButtons()
{
    m_leftButtons = new KDecoration3::DecorationButtonGroup(KDecoration3::DecorationButtonGroup::Position::Left, this, &Button::create);
    m_rightButtons = new KDecoration3::DecorationButtonGroup(KDecoration3::DecorationButtonGroup::Position::Right, this, &Button::create);
    updateButtonsGeometry();
}

void Decoration::updateButtonsGeometryDelayed()
{
    QTimer::singleShot(0, this, &Decoration::updateButtonsGeometry);
}

void Decoration::updateButtonsGeometry()
{
    const auto buttons = m_leftButtons->buttons() + m_rightButtons->buttons();
    for (KDecoration3::DecorationButton *button : buttons) {
        auto b = static_cast<Button *>(button);
        b->setGeometry(QRectF(QPointF(0, 0), b->preferredSize()));
    }
    // The buttons sit in the bar above the line under it.
    for (auto group : {m_leftButtons, m_rightButtons}) {
        group->setSpacing(ButtonGap);
    }
    m_leftButtons->setPos(QPointF(BarPad, 0));
    m_rightButtons->setPos(QPointF(size().width() - m_rightButtons->geometry().width() - BarPad, 0));
    update();
}

void Decoration::paint(QPainter *painter, const QRectF &repaintRegion)
{
    if (!window()->isShaded()) {
        painter->fillRect(rect(), Qt::transparent);
    }
    paintTitleBar(painter, repaintRegion);
}

void Decoration::paintTitleBar(QPainter *painter, const QRectF &repaintRegion)
{
    const QRectF bar(QPointF(0, 0), QSizeF(size().width(), borderTop()));
    if (!bar.intersects(repaintRegion)) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(titleBarColor());
    if (isMaximized() || !settings()->isAlphaChannelSupported()) {
        painter->drawRect(bar);
    } else {
        // Round the top corners only; the bar's foot meets the window.
        painter->setClipRect(bar, Qt::IntersectClip);
        painter->drawRoundedRect(bar.adjusted(0, 0, 0, m_cornerRadius), m_cornerRadius, m_cornerRadius);
    }

    if (m_internalSettings->drawTitleBarSeparator() && !window()->isShaded()) {
        // libadwaita's header shade: faint on a light bar, deeper on a dark one.
        const bool dark = qGray(titleBarColor().rgb()) < 128;
        const qreal line = KDecoration3::pixelSize(window()->scale());
        painter->setBrush(QColor(0, 0, 6, dark ? 92 : 18));
        painter->drawRect(QRectF(0, bar.bottom() - line, bar.width(), line));
    }
    painter->restore();

    QFont font = settings()->font();
    font.setBold(m_internalSettings->boldTitle());
    painter->setFont(font);
    painter->setPen(fontColor());
    const auto [captionRectangle, alignment] = captionRect();
    const QString caption = painter->fontMetrics().elidedText(window()->caption(), Qt::ElideMiddle, captionRectangle.width());
    painter->drawText(captionRectangle, alignment | Qt::TextSingleLine, caption);

    m_leftButtons->paint(painter, repaintRegion);
    m_rightButtons->paint(painter, repaintRegion);
}

QPair<QRectF, Qt::Alignment> Decoration::captionRect() const
{
    const qreal left = m_leftButtons->buttons().isEmpty() ? BarPad : m_leftButtons->geometry().right() + TitleGap;
    const qreal right = m_rightButtons->buttons().isEmpty() ? size().width() - BarPad : m_rightButtons->geometry().left() - TitleGap;
    const qreal height = borderTop();
    const QRectF free(left, 0, std::max(qreal(0), right - left), height);

    // Centred on the whole bar while it fits between the buttons, as GTK
    // centres a header bar's title; otherwise centred in the room left.
    QFont font = settings()->font();
    font.setBold(m_internalSettings->boldTitle());
    const qreal textWidth = QFontMetricsF(font).horizontalAdvance(window()->caption());
    const QRectF centred((size().width() - textWidth) / 2, 0, textWidth, height);
    if (centred.left() >= free.left() && centred.right() <= free.right()) {
        return qMakePair(QRectF(0, 0, size().width(), height), Qt::AlignCenter);
    }
    return qMakePair(free, Qt::AlignCenter);
}

void Decoration::updateShadow()
{
    const qreal radius = isMaximized() ? 0 : m_cornerRadius;
    if (g_shadowRadius != radius) {
        g_shadow.reset();
        g_shadowInactive.reset();
        g_shadowRadius = radius;
    }
    auto &shadow = window()->isActive() ? g_shadow : g_shadowInactive;
    if (!shadow) {
        shadow = createShadowObject(window()->isActive() ? 1.0 : InactiveShadow);
    }
    setShadow(shadow);
}

std::shared_ptr<KDecoration3::DecorationShadow> Decoration::createShadowObject(qreal strength)
{
    const QSize boxSize =
        BoxShadowRenderer::calculateMinimumBoxSize(AmbientShadow.radius).expandedTo(BoxShadowRenderer::calculateMinimumBoxSize(ContactShadow.radius));

    BoxShadowRenderer renderer;
    renderer.setBorderRadius(g_shadowRadius + 0.5);
    renderer.setBoxSize(boxSize);
    for (const ShadowLayer &layer : {AmbientShadow, ContactShadow}) {
        QColor color(Qt::black);
        color.setAlphaF(layer.opacity * strength);
        renderer.addShadow(layer.offset, layer.radius, color);
    }
    QImage texture = renderer.render();

    const QRectF outer = texture.rect();
    QRectF box(QPointF(0, 0), boxSize);
    box.moveCenter(outer.center());

    // The window covers the middle; cut it out so translucent bars show the
    // desktop rather than the shadow.
    const QMarginsF padding(box.left() - outer.left() - ShadowOverlap,
                            box.top() - outer.top() - ShadowOverlap,
                            outer.right() - box.right() - ShadowOverlap,
                            outer.bottom() - box.bottom() - ShadowOverlap);
    QRectF inner = outer - padding;
    inner.adjust(2, 2, -2, -2);

    QPainter painter(&texture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(Qt::black);
    painter.setCompositionMode(QPainter::CompositionMode_DestinationOut);
    painter.drawRoundedRect(inner, g_shadowRadius + 0.5, g_shadowRadius + 0.5);
    painter.end();

    auto shadow = std::make_shared<KDecoration3::DecorationShadow>();
    shadow->setPadding(padding);
    shadow->setInnerShadowRect(QRectF(outer.center(), QSizeF(1, 1)));
    shadow->setShadow(texture);
    return shadow;
}

} // namespace Klassy

#include "breezedecoration.moc"
