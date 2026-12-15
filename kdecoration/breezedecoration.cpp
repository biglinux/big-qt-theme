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
#include "breezeframe.h"
#include "breezesettingsprovider.h"
#include "fontweight.h"
#include "portalappearance.h"
#include "titlebaropacity.h"

#include <KDecoration3/DecorationButtonGroup>
#include <KDecoration3/DecorationShadow>
#include <KDecoration3/ScaleHelpers>

#include <KPluginFactory>
#include <KWindowEffects>

#include <QGuiApplication>
#include <QPainter>

#include <QTimer>
#include <cmath>

K_PLUGIN_FACTORY_WITH_JSON(BigDecoFactory, "breeze.json", registerPlugin<Big::Decoration>(); registerPlugin<Big::Button>();)

namespace Big
{
using KDecoration3::ColorGroup;
using KDecoration3::ColorRole;

namespace
{
// The bar's height for a title that fits, in logical pixels: roomier on a
// window that floats, tight where the window spans the screen's height.
constexpr qreal BarHeight = 38;
constexpr qreal CompactBarHeight = 28;
// Between two buttons, and between the bar's end and its outer button: with
// a button's 5 pixels around its circle, GTK's 13 pixels between circles and
// 12 from the window's side, or 10 on a compact bar.
constexpr qreal ButtonGap = 3;
constexpr qreal BarPad = 7;
constexpr qreal CompactBarPad = 5;
// libadwaita rims a dark window with 7 % of white inside its edge.
constexpr qreal DarkOutlineAlpha = 0.07;
// Between the title and the buttons beside it.
constexpr qreal TitleGap = 6;
// Room the pointer has to resize a frame with no sides.
constexpr qreal ResizeReach = 6;

constexpr int ShadowOverlap = 4;

//* A shadow every window in one state shares, kept while its recipe holds.
struct SharedShadow {
    QList<FrameShadowLayer> layers;
    qreal radius = -1;
    std::shared_ptr<KDecoration3::DecorationShadow> shadow;
};
SharedShadow g_activeShadow;
SharedShadow g_inactiveShadow;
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
        g_activeShadow = {};
        g_inactiveShadow = {};
    }
}

qreal Decoration::animationsDuration() const
{
    return SettingsProvider::self()->animationDuration();
}

qreal Decoration::barHeight() const
{
    return m_barHeight;
}

bool Decoration::isCompact() const
{
    return window()->isMaximizedVertically() || (window()->adjacentScreenEdges() & (Qt::TopEdge | Qt::BottomEdge)) == (Qt::TopEdge | Qt::BottomEdge);
}

qreal Decoration::barPad() const
{
    return isCompact() ? CompactBarPad : BarPad;
}

qreal Decoration::buttonCircle() const
{
    return std::clamp(barHeight() - 4, qreal(12), qreal(m_internalSettings->buttonSize()));
}

qreal Decoration::buttonIcon() const
{
    // The glyph stays libadwaita's 16 pixels; a larger button grows around it.
    return std::min(qreal(16), std::round(buttonCircle() * 2 / 3));
}

int Decoration::titleBarAlpha() const
{
    // High contrast promises the title over a plane of known color, which
    // the desktop showing through would break; without blur the desktop
    // would show sharp through the bar.
    const bool opaqueSurfaces = PortalAppearance::self()->highContrast() || !m_blurAvailable;
    return Big::titleBarAlpha(*m_internalSettings, window()->isActive(), isMaximized(), opaqueSurfaces);
}

QColor Decoration::titleBarColor() const
{
    QColor color = window()->color(window()->isActive() ? ColorGroup::Active : ColorGroup::Inactive, ColorRole::TitleBar);
    color.setAlpha(titleBarAlpha());
    return color;
}

QPainterPath Decoration::barShape() const
{
    const QRectF bar(QPointF(0, 0), QSizeF(size().width(), borderTop()));
    const bool square = isTiled() || !settings()->isAlphaChannelSupported();
    return titleBarShape(bar, square ? 0 : m_cornerRadius);
}

QFont Decoration::titleFont() const
{
    const QFont font = settings()->font();
    return m_internalSettings->boldTitle() ? withWeight(font, QFont::Bold) : font;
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

bool Decoration::isTiled() const
{
    return isLeftEdge() || isRightEdge() || isBottomEdge() || window()->adjacentScreenEdges().testFlag(Qt::TopEdge);
}

bool Decoration::init()
{
    // Settings reach the decoration when KWin reconfigures, which BigStyle
    // asks for after writing them.
    reconfigure();
    updateTitleBar();

    auto s = settings();
    connect(s.get(), &KDecoration3::DecorationSettings::fontChanged, this, &Decoration::recalculateBorders);
    connect(s.get(), &KDecoration3::DecorationSettings::decorationButtonsLeftChanged, this, &Decoration::updateButtonsGeometryDelayed);
    connect(s.get(), &KDecoration3::DecorationSettings::decorationButtonsRightChanged, this, &Decoration::updateButtonsGeometryDelayed);
    connect(s.get(), &KDecoration3::DecorationSettings::reconfigured, SettingsProvider::self(), &SettingsProvider::reconfigure, Qt::UniqueConnection);
    connect(s.get(), &KDecoration3::DecorationSettings::reconfigured, this, &Decoration::reconfigure);
    connect(s.get(), &KDecoration3::DecorationSettings::reconfigured, this, &Decoration::updateButtonsGeometryDelayed);
    connect(s.get(), &KDecoration3::DecorationSettings::alphaChannelSupportedChanged, this, [this]() {
        updateTranslucency();
        update();
    });
    connect(PortalAppearance::self(), &PortalAppearance::highContrastChanged, this, [this]() {
        updateTranslucency();
        update();
    });
    connect(SettingsProvider::self(), &SettingsProvider::kwinPluginsChanged, this, [this]() {
        updateTranslucency();
        update();
    });

    auto c = window();
    connect(c, &KDecoration3::DecoratedWindow::activeChanged, this, [this]() {
        recalculateBorders();
        updateTranslucency();
        update();
    });
    connect(c, &KDecoration3::DecoratedWindow::paletteChanged, this, [this]() {
        recalculateBorders();
        updateTranslucency();
        update();
    });
    connect(c, &KDecoration3::DecoratedWindow::captionChanged, this, [this]() {
        update(titleBar());
    });
    connect(c, &KDecoration3::DecoratedWindow::adjacentScreenEdgesChanged, this, &Decoration::recalculateBorders);
    connect(c, &KDecoration3::DecoratedWindow::adjacentScreenEdgesChanged, this, &Decoration::updateTranslucency);
    connect(c, &KDecoration3::DecoratedWindow::maximizedHorizontallyChanged, this, &Decoration::recalculateBorders);
    connect(c, &KDecoration3::DecoratedWindow::maximizedVerticallyChanged, this, &Decoration::recalculateBorders);
    connect(c, &KDecoration3::DecoratedWindow::shadedChanged, this, &Decoration::recalculateBorders);
    connect(c, &KDecoration3::DecoratedWindow::maximizedChanged, this, &Decoration::updateTranslucency);
    connect(c, &KDecoration3::DecoratedWindow::widthChanged, this, &Decoration::updateTitleBar);
    connect(c, &KDecoration3::DecoratedWindow::widthChanged, this, &Decoration::updateTranslucency);
    connect(c, &KDecoration3::DecoratedWindow::widthChanged, this, &Decoration::updateButtonsGeometry);
    connect(c, &KDecoration3::DecoratedWindow::maximizedChanged, this, &Decoration::updateButtonsGeometry);
    connect(c, &KDecoration3::DecoratedWindow::maximizedHorizontallyChanged, this, &Decoration::updateButtonsGeometry);
    connect(c, &KDecoration3::DecoratedWindow::adjacentScreenEdgesChanged, this, &Decoration::updateButtonsGeometry);
    connect(c, &KDecoration3::DecoratedWindow::nextScaleChanged, this, &Decoration::recalculateBorders);
    connect(this, &KDecoration3::Decoration::bordersChanged, this, &Decoration::updateTitleBar);
    connect(this, &KDecoration3::Decoration::bordersChanged, this, &Decoration::updateTranslucency);
    connect(this, &KDecoration3::Decoration::bordersChanged, this, &Decoration::updateButtonsGeometry);

    if (style() == KDecoration3::Style::Titled) {
        createButtons();
    }
    return true;
}

void Decoration::reconfigure()
{
    m_internalSettings = SettingsProvider::self()->internalSettings();
    m_cornerRadius = m_internalSettings->windowCornerRadius();

    recalculateBorders();
    updateTranslucency();
    update();
}

void Decoration::recalculateBorders()
{
    const qreal scale = window()->nextScale();
    // A title in a large font gets a taller bar rather than a clipped one.
    const qreal text = QFontMetricsF(settings()->font()).height() + 2 * barPad();
    m_barHeight = KDecoration3::snapToPixelGrid(std::max(isCompact() ? CompactBarHeight : BarHeight, text), scale);
    // A shadow-only frame, which KWin puts around client-side decorations,
    // has no bar.
    setBorders(QMarginsF(0, style() == KDecoration3::Style::Shadow ? 0 : m_barHeight, 0, 0));

    // A frame with no sides still resizes from where its sides would be, and
    // from a band above the bar.
    const qreal reach = KDecoration3::snapToPixelGrid(ResizeReach, scale);
    const qreal top = window()->isMaximizedVertically() ? 0 : reach;
    setResizeOnlyBorders(QMarginsF(isLeftEdge() ? 0 : reach, top, isRightEdge() ? 0 : reach, isBottomEdge() ? 0 : reach));

    // Every corner rounds, the bottom ones too since there are no sides.
    const qreal radius = isTiled() ? 0 : KDecoration3::snapToPixelGrid(m_cornerRadius, scale);
    setBorderRadius(KDecoration3::BorderRadius(radius));
    // A window against the screen's sides has no edge to draw, as in GTK.
    if (isTiled() || style() == KDecoration3::Style::Shadow) {
        setBorderOutline(KDecoration3::BorderOutline());
    } else {
        // KWin draws the outline outside the window: an opaque rim of the
        // window's color lit as GTK lights its edge. A light window has the
        // shadow's ring alone, as in GTK.
        QColor frame = window()->palette().color(window()->isActive() ? QPalette::Active : QPalette::Inactive, QPalette::Window);
        frame.setAlpha(255);
        if (qGray(frame.rgb()) < 128) {
            const auto lift = [](float channel) {
                return channel + (1 - channel) * DarkOutlineAlpha;
            };
            const QColor ink = QColor::fromRgbF(lift(frame.redF()), lift(frame.greenF()), lift(frame.blueF()));
            setBorderOutline(KDecoration3::BorderOutline(KDecoration3::pixelSize(scale), ink, KDecoration3::BorderRadius(radius)));
        } else {
            setBorderOutline(KDecoration3::BorderOutline());
        }
    }
    updateShadow();
}

void Decoration::updateTitleBar()
{
    setTitleBar(QRectF(0, 0, size().width(), borderTop()));
}

void Decoration::updateTranslucency()
{
    // Inside KWin this asks whether the blur effect is loaded. KWin tells
    // decorations of no change to it, so every update reads it again.
    m_blurAvailable = KWindowEffects::isEffectAvailable(KWindowEffects::BlurBehind);
    const bool translucent = titleBarAlpha() < 255;
    // Rounded corners let the desktop through even on an opaque bar; a tiled
    // window and a screen without alpha have square ones (barShape).
    setOpaque(!translucent && (isTiled() || !settings()->isAlphaChannelSupported()));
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
    // A shadow-only frame has none.
    if (!m_leftButtons) {
        return;
    }
    // Integrated buttons are part of the bar: side by side, against its ends.
    const bool integrated = m_internalSettings->buttonShape() == InternalSettings::EnumButtonShape::ShapeIntegrated;
    const qreal gap = integrated ? 0 : ButtonGap;
    const qreal pad = integrated ? 0 : barPad();
    // Against a screen edge the outer button takes the pad, so a pointer
    // pushed into the screen corner lands on it.
    const qreal leftReach = isLeftEdge() ? pad : 0;
    const qreal rightReach = isRightEdge() ? pad : 0;
    const auto visible = [](const KDecoration3::DecorationButton *button) {
        return button->isVisible();
    };
    const auto left = m_leftButtons->buttons();
    const auto right = m_rightButtons->buttons();
    // Right to left, KDecoration3 lays each group out from its right end, so
    // a group's outer button is the other end of its list.
    const bool rtl = QGuiApplication::layoutDirection() == Qt::RightToLeft;
    const auto outermost = [&visible](const QList<KDecoration3::DecorationButton *> &buttons, bool fromEnd) -> KDecoration3::DecorationButton * {
        if (fromEnd) {
            const auto it = std::find_if(buttons.crbegin(), buttons.crend(), visible);
            return it == buttons.crend() ? nullptr : *it;
        }
        const auto it = std::find_if(buttons.cbegin(), buttons.cend(), visible);
        return it == buttons.cend() ? nullptr : *it;
    };
    const KDecoration3::DecorationButton *outerLeft = outermost(left, rtl);
    const KDecoration3::DecorationButton *outerRight = outermost(right, !rtl);
    for (KDecoration3::DecorationButton *button : left + right) {
        // A hidden outer button hands its reach to the next one; the groups
        // make new buttons when the layout changes.
        connect(button, &KDecoration3::DecorationButton::visibilityChanged, this, &Decoration::updateButtonsGeometry, Qt::UniqueConnection);
        const qreal leftMargin = button == outerLeft ? leftReach : 0;
        const qreal rightMargin = button == outerRight ? rightReach : 0;
        static_cast<Button *>(button)->setEdgeReach(QMarginsF(leftMargin, 0, rightMargin, 0));
    }
    for (auto group : {m_leftButtons, m_rightButtons}) {
        group->setSpacing(gap);
    }
    m_leftButtons->setPos(QPointF(pad - leftReach, 0));
    m_rightButtons->setPos(QPointF(size().width() - m_rightButtons->geometry().width() - pad + rightReach, 0));
    // KDecoration3 keeps the spacing after a visible button whose followers
    // are hidden, so each group moves until its outer visible button meets
    // the edge.
    const auto visibleBounds = [&visible](const QList<KDecoration3::DecorationButton *> &buttons) {
        QRectF bounds;
        for (const KDecoration3::DecorationButton *button : buttons) {
            if (visible(button)) {
                bounds |= button->geometry();
            }
        }
        return bounds;
    };
    if (const QRectF bounds = visibleBounds(left); bounds.isValid()) {
        m_leftButtons->setPos(m_leftButtons->geometry().topLeft() + QPointF(pad - leftReach - bounds.left(), 0));
    }
    if (const QRectF bounds = visibleBounds(right); bounds.isValid()) {
        m_rightButtons->setPos(m_rightButtons->geometry().topLeft() + QPointF(size().width() - pad + rightReach - bounds.right(), 0));
    }
    update();
}

void Decoration::paint(QPainter *painter, const QRectF &repaintRegion)
{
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
    painter->drawPath(barShape());
    painter->restore();

    painter->setFont(titleFont());
    painter->setPen(fontColor());
    const auto [captionRectangle, alignment] = captionRect();
    const QString caption = painter->fontMetrics().elidedText(window()->caption(), Qt::ElideMiddle, captionRectangle.width());
    painter->drawText(captionRectangle, alignment | Qt::TextSingleLine, caption);

    m_leftButtons->paint(painter, repaintRegion);
    m_rightButtons->paint(painter, repaintRegion);
}

QPair<QRectF, Qt::Alignment> Decoration::captionRect() const
{
    const qreal left = m_leftButtons->buttons().isEmpty() ? barPad() : m_leftButtons->geometry().right() + TitleGap;
    const qreal right = m_rightButtons->buttons().isEmpty() ? size().width() - barPad() : m_rightButtons->geometry().left() - TitleGap;
    const qreal height = borderTop();
    const QRectF free(left, 0, std::max(qreal(0), right - left), height);

    // Centred on the whole bar while it fits between the buttons, as GTK
    // centres a header bar's title; otherwise centred in the room left.
    const qreal textWidth = QFontMetricsF(titleFont()).horizontalAdvance(window()->caption());
    const QRectF centred((size().width() - textWidth) / 2, 0, textWidth, height);
    if (centred.left() >= free.left() && centred.right() <= free.right()) {
        return qMakePair(QRectF(0, 0, size().width(), height), Qt::AlignCenter);
    }
    return qMakePair(free, Qt::AlignCenter);
}

void Decoration::updateShadow()
{
    // One radius for every window: a maximized window's shadow is off screen,
    // and two radii would rebuild the shared shadows on every focus change.
    const bool active = window()->isActive();
    const QList<FrameShadowLayer> layers = frameShadowLayers(*m_internalSettings, active);
    SharedShadow &shared = active ? g_activeShadow : g_inactiveShadow;
    if (shared.layers != layers || shared.radius != m_cornerRadius) {
        shared = {layers, m_cornerRadius, layers.isEmpty() ? nullptr : createShadowObject(layers, m_cornerRadius)};
    }
    setShadow(shared.shadow);
}

std::shared_ptr<KDecoration3::DecorationShadow> Decoration::createShadowObject(const QList<FrameShadowLayer> &layers, qreal radius)
{
    // Room for the window's rounded corners too, which the cut-out follows.
    const int corners = 2 * qCeil(radius) + 1;
    QSize boxSize(corners, corners);
    for (const FrameShadowLayer &layer : layers) {
        boxSize = boxSize.expandedTo(BoxShadowRenderer::calculateMinimumBoxSize(layer.radius));
    }

    // The box sits ShadowOverlap inside the window, so the shadow reaches under
    // its rounded corners; each layer spreads that much more to cast from
    // the window's edge, as CSS does.
    BoxShadowRenderer renderer;
    renderer.setBorderRadius(std::max(qreal(0), radius - ShadowOverlap) + 0.5);
    renderer.setBoxSize(boxSize);
    for (const FrameShadowLayer &layer : layers) {
        renderer.addShadow(layer.offset, layer.radius, layer.color, layer.spread + ShadowOverlap);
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
    BoxShadowRenderer::cutOutWindow(texture, (outer - padding).adjusted(2, 2, -2, -2), radius + 0.5);

    auto shadow = std::make_shared<KDecoration3::DecorationShadow>();
    shadow->setPadding(padding);
    shadow->setInnerShadowRect(QRectF(outer.center(), QSizeF(1, 1)));
    shadow->setShadow(texture);
    return shadow;
}

} // namespace Big

#include "breezedecoration.moc"
