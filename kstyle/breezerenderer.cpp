/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2021-2025 Paul A McAuley <kde@paulmcauley.com>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezerenderer.h"

#include "breeze_logging.h"
#include "breezepropertynames.h"
#include "breezestyleconfigdata.h"
#include "breezestyletypes.h"
#include "titlebaropacity.h"

#include <KColorScheme>
#include <KColorUtils>
#include <KIconColors>
#include <KIconLoader>
#include <KWindowSystem>
#if __has_include(<KX11Extras>)
#include <KX11Extras>
#endif

#include <algorithm>
#include <memory>

#include <QApplication>
#include <QFileInfo>
#include <QMenu>
#include <QPainter>
#include <QPixmapCache>
#include <QStandardPaths>
#include <QtMath>
#include <qdrawutil.h>

namespace Big
{

//* contrast for arrow and treeline rendering
static const qreal arrowShade = 0.15;

static const qreal highlightBackgroundAlpha = Metrics::Blend_Value;

static const auto radioCheckSunkenDarkeningFactor = 110;

QColor accentForeground(const QPalette &palette, QPalette::ColorGroup group)
{
    const QColor text = palette.color(group, QPalette::HighlightedText);
    const QColor fill = palette.color(group, AccentRole);
    if (fill == palette.color(group, QPalette::Highlight) || KColorUtils::contrastRatio(text, fill) >= 3.0) {
        return text;
    }
    const QColor black(Qt::black);
    const QColor white(Qt::white);
    return KColorUtils::contrastRatio(black, fill) >= KColorUtils::contrastRatio(white, fill) ? black : white;
}

//* The palette a disabled mark takes its active accent from. Kirigami hands Qt
//* Quick controls a palette whose every group holds the disabled colours, so
//* its active accent is already the dimmed one; the application's is the
//* accent a disabled mark dims.
static QPalette accentSource(const QPalette &palette)
{
    // Flat in the text too: a widget's own accent, set alike in every group,
    // keeps its usual text colours apart.
    if (palette.currentColorGroup() == QPalette::Disabled && palette.color(QPalette::Active, AccentRole) == palette.color(QPalette::Disabled, AccentRole)
        && palette.color(QPalette::Active, QPalette::WindowText) == palette.color(QPalette::Disabled, QPalette::WindowText)) {
        return QApplication::palette();
    }
    return palette;
}

//____________________________________________________________________
Renderer::Renderer(KSharedConfig::Ptr config)
    : QObject()
    , _config(std::move(config))
    , _decorationConfig(new InternalSettings())
{
}

//____________________________________________________________________
KSharedConfig::Ptr Renderer::config() const
{
    return _config;
}

//____________________________________________________________________
QSharedPointer<InternalSettings> Renderer::decorationConfig() const
{
    return _decorationConfig;
}

KSharedConfigPtr Renderer::colorSchemeConfig() const
{
    return _colorSchemeConfig;
}

QString Renderer::contrastSchemePath() const
{
    const QString name = StyleConfigData::highContrastColorScheme();
    if (!AdwaitaMetrics::highContrast() || name.isEmpty()) {
        return QString();
    }
    // A name that is not a bare file name would reach outside color-schemes.
    if (name.contains(QLatin1Char('/')) || QFileInfo(name).fileName() != name) {
        qCWarning(BIG_QT_THEME) << "HighContrastColorScheme is not a file name, ignored:" << name;
        return QString();
    }
    return QStandardPaths::locate(QStandardPaths::GenericDataLocation, QStringLiteral("color-schemes/%1.colors").arg(name));
}

//____________________________________________________________________
void Renderer::loadConfig()
{
    // Take a copy of the configuration flags the metrics header exposes, so
    // nothing on a paint or event path has to reach the config singleton.
    _decorationConfig->load();
    AdwaitaMetrics::refreshConfigurationCache(*_decorationConfig);
    ++_cacheGeneration;

    _config->reparseConfiguration();

    const QString contrastScheme = contrastSchemePath();
    const QString colorSchemePath = contrastScheme.isEmpty() ? qApp->property("KDE_COLOR_SCHEME_PATH").toString() : contrastScheme;
    if (colorSchemePath.isEmpty() || colorSchemePath == QStringLiteral("kdeglobals")) {
        _colorSchemeConfig = KSharedConfig::openConfig();
    } else {
        _colorSchemeConfig = KSharedConfig::openConfig(colorSchemePath, KConfig::SimpleConfig);
    }

    _viewHoverBrush = KStatefulBrush(KColorScheme::View, KColorScheme::HoverColor, _colorSchemeConfig);
    _viewNeutralTextBrush = KStatefulBrush(KColorScheme::View, KColorScheme::NeutralText, _colorSchemeConfig);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    _contrastBias = KColorScheme::frameContrast();
#else
    _contrastBias = 0.2;
#endif

    // The title bar's colour, which the tools area under it continues: the
    // scheme's header, its alpha the bar's opacity.
    const bool hasHeaderColors = KColorScheme::isColorSetSupported(_colorSchemeConfig, KColorScheme::Header);
    if (hasHeaderColors) {
        _activeTitleBarColor = KColorScheme(QPalette::Active, KColorScheme::Header, _colorSchemeConfig).background().color();
        _inactiveTitleBarColor = KColorScheme(QPalette::Inactive, KColorScheme::Header, _colorSchemeConfig).background().color();
    } else {
        const KConfigGroup wm(_colorSchemeConfig, QStringLiteral("WM"));
        _activeTitleBarColor = wm.readEntry("activeBackground", QColor(Qt::black));
        _inactiveTitleBarColor = wm.readEntry("inactiveBackground", QColor(Qt::black));
    }
    if (_activeTitleBarColor.alpha() == 255) {
        _activeTitleBarColor.setAlpha(titleBarAlpha(*_decorationConfig, true, false, AdwaitaMetrics::opaqueSurfaces()));
    }
    if (_inactiveTitleBarColor.alpha() == 255) {
        _inactiveTitleBarColor.setAlpha(titleBarAlpha(*_decorationConfig, false, false, AdwaitaMetrics::opaqueSurfaces()));
    }
}

//____________________________________________________________________
QColor Renderer::frameOutlineColor(const QPalette &palette, bool mouseOver, bool hasFocus, qreal opacity, AnimationMode mode) const
{
    QColor outline(KColorUtils::mix(palette.color(QPalette::Window), palette.color(QPalette::WindowText), frameIntensityBias()));

    // focus takes precedence over hover
    if (mode == AnimationFocus) {
        const QColor focus(focusColor(palette));
        const QColor hover(hoverColor(palette));

        if (mouseOver) {
            outline = KColorUtils::mix(hover, focus, opacity);
        } else {
            outline = KColorUtils::mix(outline, focus, opacity);
        }

    } else if (hasFocus) {
        outline = focusColor(palette);

    } else if (mode == AnimationHover) {
        const QColor hover(hoverColor(palette));
        outline = KColorUtils::mix(outline, hover, opacity);

    } else if (mouseOver) {
        outline = hoverColor(palette);
    }

    return outline;
}

//____________________________________________________________________
QColor Renderer::frameBackgroundColor(const QPalette &palette, QPalette::ColorGroup group) const
{
    return KColorUtils::mix(palette.color(group, QPalette::Window), palette.color(group, QPalette::Base), Metrics::Blend_Value);
}

//____________________________________________________________________
QColor Renderer::arrowColor(const QPalette &palette, QPalette::ColorGroup group, QPalette::ColorRole role) const
{
    switch (role) {
    case QPalette::Text:
        return KColorUtils::mix(palette.color(group, QPalette::Text), palette.color(group, QPalette::Base), arrowShade);
    case QPalette::WindowText:
        return KColorUtils::mix(palette.color(group, QPalette::WindowText), palette.color(group, QPalette::Window), arrowShade);
    case QPalette::ButtonText:
        return KColorUtils::mix(palette.color(group, QPalette::ButtonText), palette.color(group, QPalette::Button), arrowShade);
    default:
        return palette.color(group, role);
    }
}

//____________________________________________________________________
QColor Renderer::arrowColor(const QPalette &palette, bool mouseOver, bool hasFocus, qreal opacity, AnimationMode mode) const
{
    QColor outline(arrowColor(palette, QPalette::WindowText));
    if (mode == AnimationHover) {
        const QColor focus(focusColor(palette));
        const QColor hover(hoverColor(palette));
        if (hasFocus) {
            outline = KColorUtils::mix(focus, hover, opacity);
        } else {
            outline = KColorUtils::mix(outline, hover, opacity);
        }

    } else if (mouseOver) {
        outline = hoverColor(palette);

    } else if (mode == AnimationFocus) {
        const QColor focus(focusColor(palette));
        outline = KColorUtils::mix(outline, focus, opacity);

    } else if (hasFocus) {
        outline = focusColor(palette);
    }

    return outline;
}

//______________________________________________________________________________
QColor Renderer::separatorColor(const QPalette &palette) const
{
    const qreal opacity = palette.color(QPalette::Window).lightnessF() < 0.5 ? 0.36 : 0.07;
    return shadowColor(palette, opacity);
}

//____________________________________________________________________
QColor Renderer::alphaColor(QColor color, qreal alpha) const
{
    if (alpha >= 0 && alpha < 1.0) {
        color.setAlphaF(alpha * color.alphaF());
    }
    return color;
}

//______________________________________________________________________________
void Renderer::renderFocusRect(QPainter *painter, const QRectF &rect, const QBrush &brush, const QColor &outline, Sides sides, qreal radiusOverride) const
{
    painter->save();
    painter->setRenderHints(QPainter::Antialiasing);
    painter->setBrush(brush);

    if (!(outline.isValid() && sides)) {
        painter->setPen(Qt::NoPen);
        const qreal radius = radiusOverride >= 0 ? radiusOverride : AdwaitaMetrics::selectionRadius();
        painter->drawRoundedRect(rect, radius, radius);

    } else {
        painter->setClipRect(rect);

        QRectF copy(strokedRect(rect));

        const qreal radius(radiusOverride >= 0 ? radiusOverride : frameRadius(PenWidth::Frame));
        if (!(sides & SideTop)) {
            copy.adjust(0, -radius, 0, 0);
        }
        if (!(sides & SideBottom)) {
            copy.adjust(0, 0, 0, radius);
        }
        if (!(sides & SideLeft)) {
            copy.adjust(-radius, 0, 0, 0);
        }
        if (!(sides & SideRight)) {
            copy.adjust(0, 0, radius, 0);
        }

        painter->setPen(outline);
        // painter->setBrush( Qt::NoBrush );
        painter->drawRoundedRect(copy, radius, radius);
    }

    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderFocusLine(QPainter *painter, const QRectF &rect, const QColor &color) const
{
    if (!color.isValid()) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, false);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(color);

    painter->translate(0, 2);
    painter->drawLine(rect.bottomLeft(), rect.bottomRight());
    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderFocusRing(QPainter *painter, const QRectF &rect, const QPalette &palette, qreal opacity, qreal radius) const
{
    if (opacity <= 0) {
        return;
    }
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(alphaColor(focusColor(palette), opacity), AdwaitaMetrics::FocusOutlineWidth));
    painter->drawRoundedRect(strokedRect(rect, AdwaitaMetrics::FocusOutlineWidth), radius, radius);
    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderFrameWithSides(QPainter *painter, const QRectF &rect, const QColor &color, Qt::Edges edges, const QColor &outline) const
{
    painter->save();

    painter->setRenderHint(QPainter::Antialiasing);

    QRectF frameRect(rect);

    // set brush
    painter->setBrush(color);
    painter->setPen(Qt::NoPen);

    // render
    painter->drawRect(frameRect);

    // set brush again
    painter->setBrush(Qt::NoBrush);
    painter->setPen(outline);

    // manually apply the effects of StrokedRect here but only to the edges with a frame
    if (edges & Qt::LeftEdge) {
        frameRect.adjust(0.5, 0.0, 0.0, 0.0);
    }
    if (edges & Qt::RightEdge) {
        frameRect.adjust(0.0, 0, -0.5, 0.0);
    }
    if (edges & Qt::TopEdge) {
        frameRect.adjust(0.0, 0.5, 0.0, 0.0);
    }
    if (edges & Qt::BottomEdge) {
        frameRect.adjust(0.0, 0.0, 0.0, -0.5);
    }

    // draw lines
    if (edges & Qt::LeftEdge) {
        painter->drawLine(QLineF(frameRect.topLeft(), frameRect.bottomLeft()));
    }
    if (edges & Qt::RightEdge) {
        painter->drawLine(QLineF(frameRect.topRight(), frameRect.bottomRight()));
    }
    if (edges & Qt::TopEdge) {
        painter->drawLine(QLineF(frameRect.topLeft(), frameRect.topRight()));
    }
    if (edges & Qt::BottomEdge) {
        painter->drawLine(QLineF(frameRect.bottomLeft(), frameRect.bottomRight()));
    }

    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderFrame(QPainter *painter, const QRectF &rect, const QColor &color, const QColor &outline, qreal radius) const
{
    painter->setRenderHint(QPainter::Antialiasing);

    QRectF frameRect(rect);
    if (radius < 0) {
        radius = frameRadius(PenWidth::NoPen);
    }

    // set pen
    if (outline.isValid()) {
        painter->setPen(outline);
        frameRect = strokedRect(frameRect);
        radius = frameRadiusForNewPenWidth(radius, PenWidth::Frame);

    } else {
        painter->setPen(Qt::NoPen);
    }

    // set brush
    if (color.isValid()) {
        painter->setBrush(color);
    } else {
        painter->setBrush(Qt::NoBrush);
    }

    paintRoundedFrame(painter, frameRect, AllCorners, radius, painter->brush(), painter->pen());
}

//______________________________________________________________________________
void Renderer::renderSidePanelFrame(QPainter *painter, const QRectF &rect, const QColor &outline, Side side) const
{
    // check color
    if (!outline.isValid()) {
        return;
    }

    // adjust rect
    QRectF frameRect(strokedRect(rect));

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(outline);

    // render
    switch (side) {
    default:
    case SideLeft:
        painter->drawLine(frameRect.topRight(), frameRect.bottomRight());
        break;

    case SideTop:
        painter->drawLine(frameRect.topLeft(), frameRect.topRight());
        break;

    case SideRight:
        painter->drawLine(frameRect.topLeft(), frameRect.bottomLeft());
        break;

    case SideBottom:
        painter->drawLine(frameRect.bottomLeft(), frameRect.bottomRight());
        break;

    case AllSides: {
        const qreal radius(frameRadius(PenWidth::Frame));
        painter->drawRoundedRect(frameRect, radius, radius);
        break;
    }
    }
}

//______________________________________________________________________________
void Renderer::renderMenuFrame(QPainter *painter,
                               const QRectF &rect,
                               const QColor &color,
                               const QColor &outline,
                               bool roundCorners,
                               Qt::Edges seamlessEdges,
                               qreal radiusOverride) const
{
    painter->save();

    // set brush
    if (color.isValid()) {
        painter->setBrush(color);
    } else {
        painter->setBrush(Qt::NoBrush);
    }

    // We simulate being able to independently adjust corner radii by
    // setting a clip region and then extending the rectangle beyond it.
    if (seamlessEdges != Qt::Edges()) {
        painter->setClipRect(rect);
    }

    if (roundCorners) {
        painter->setRenderHint(QPainter::Antialiasing);
        QRectF frameRect(rect);
        qreal radius(radiusOverride >= 0 ? radiusOverride : frameRadius(PenWidth::NoPen));

        frameRect.adjust( //
            seamlessEdges.testFlag(Qt::LeftEdge) ? -radius : 0,
            seamlessEdges.testFlag(Qt::TopEdge) ? -radius : 0,
            seamlessEdges.testFlag(Qt::RightEdge) ? radius : 0,
            seamlessEdges.testFlag(Qt::BottomEdge) ? radius : 0);

        // set pen
        if (outline.isValid()) {
            painter->setPen(outline);
            frameRect = strokedRect(frameRect);
            radius = frameRadiusForNewPenWidth(radius, PenWidth::Frame);

        } else {
            painter->setPen(Qt::NoPen);
        }

        paintRoundedFrame(painter, frameRect, AllCorners, radius, painter->brush(), painter->pen());

    } else {
        painter->setRenderHint(QPainter::Antialiasing, false);
        QRectF frameRect(rect);

        frameRect.adjust( //
            seamlessEdges.testFlag(Qt::LeftEdge) ? 1 : 0,
            seamlessEdges.testFlag(Qt::TopEdge) ? 1 : 0,
            seamlessEdges.testFlag(Qt::RightEdge) ? -1 : 0,
            seamlessEdges.testFlag(Qt::BottomEdge) ? -1 : 0);

        if (outline.isValid()) {
            painter->setPen(outline);
            frameRect.adjust(0, 0, -1, -1);

        } else {
            painter->setPen(Qt::NoPen);
        }

        painter->drawRect(frameRect);
    }

    painter->restore();
}

QRegion Renderer::menuFrameRegion(const QMenu *widget)
{
    if (!widget) {
        return {};
    }

    const bool hasAlpha(hasAlphaChannel(widget));
    const auto seamlessEdges = menuSeamlessEdges(widget);
    const auto roundCorners = hasAlpha;

    if (roundCorners) {
        QRectF frameRect(widget->rect());

        qreal radius(AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactMenuPopoverRadius : AdwaitaMetrics::popoverRadius());

        frameRect.adjust( //
            seamlessEdges.testFlag(Qt::LeftEdge) ? -radius : 0,
            seamlessEdges.testFlag(Qt::TopEdge) ? -radius : 0,
            seamlessEdges.testFlag(Qt::RightEdge) ? radius : 0,
            seamlessEdges.testFlag(Qt::BottomEdge) ? radius : 0);

        // outline is always valid/drawn
        frameRect = strokedRect(frameRect);
        radius = frameRadiusForNewPenWidth(radius, PenWidth::Frame);

        QPainterPath path;
        path.addRoundedRect(frameRect, radius, radius);
        return QRegion(path.toFillPolygon().toPolygon()).intersected(widget->rect());
    }

    return QRegion(widget->rect());
}

//______________________________________________________________________________
void Renderer::renderButtonFrame(QPainter *painter,
                                 const QRectF &rect,
                                 const QPalette &palette,
                                 const ButtonFrameState &stateProperties,
                                 qreal bgAnimation,
                                 qreal penAnimation,
                                 qreal focusAnimation) const
{
    bool enabled = stateProperties.enabled;
    bool visualFocus = stateProperties.visualFocus;
    bool hovered = stateProperties.hovered;
    bool down = stateProperties.down;
    bool checked = stateProperties.checked;
    bool flat = stateProperties.flat;
    bool defaultButton = stateProperties.defaultButton;
    bool isActiveWindow = stateProperties.isActiveWindow;
    const bool roundButton = stateProperties.roundButton;
    const bool squareButton = stateProperties.squareButton;
    const bool linkedLeft = stateProperties.linkedLeft;
    const bool linkedRight = stateProperties.linkedRight;
    const bool compactToolBarButton = stateProperties.compactToolBarButton;
    const bool toolBarButton = flat && stateProperties.toolBarButton;
    // A tonal button is opaque in the palette's button colour, and in the
    // accent when checked, a flat one too.
    const bool tonal = AdwaitaMetrics::tonalButtons() && !defaultButton && (!flat || checked || toolBarButton);

    if (!enabled) {
        visualFocus = false;
        hovered = false;
        down = false;
    }

    const auto animationProgress = [](qreal opacity, bool isActive) {
        return opacity == AnimationData::OpacityInvalid ? (isActive ? 1.0 : 0.0) : qBound(0.0, opacity, 1.0);
    };
    const qreal hoverProgress = visualFocus && !hovered && !down ? 0.0 : animationProgress(penAnimation, hovered || down);
    const qreal pressedProgress = animationProgress(bgAnimation, down);
    const qreal focusProgress = animationProgress(focusAnimation, visualFocus);

    // don't render background if flat and not hovered, down, checked, or given visual focus
    if (flat && !(hovered || down || checked || visualFocus) && bgAnimation == AnimationData::OpacityInvalid && penAnimation == AnimationData::OpacityInvalid
        && focusProgress <= 0 && !AdwaitaMetrics::functionalDepthEnabled() && !tonal) {
        return;
    }

    QRectF shadowedRect = this->shadowedRect(rect);
    QRectF frameRect = strokedRect(shadowedRect);
    // setting color group to work around KColorScheme feature
    QBrush bgBrush;
    QBrush penBrush;

    if (AdwaitaMetrics::raisedRoom()) {
        shadowedRect = rect.marginsRemoved(AdwaitaMetrics::depthRoom(!flat || toolBarButton, toolBarButton));
    }
    if (linkedLeft) {
        shadowedRect.setLeft(rect.left());
    }
    if (linkedRight) {
        shadowedRect.setRight(rect.right());
    }
    QPalette activePalette(palette);
    activePalette.setCurrentColorGroup(QPalette::Active);
    const QColor parentSurface = activePalette.window().color();
    const QColor parentTextColor = activePalette.windowText().color();
    const bool tonalChecked = tonal && checked;
    const QColor buttonColor = tonalChecked ? activePalette.color(AccentRole) : activePalette.button().color();
    const QColor buttonTextColor = tonalChecked ? accentForeground(activePalette, QPalette::Active) : activePalette.buttonText().color();
    const auto colorDifference = [](const QColor &left, const QColor &right) {
        return qAbs(left.red() - right.red()) + qAbs(left.green() - right.green()) + qAbs(left.blue() - right.blue());
    };
    // Explicit semantic palettes replace both roles, like GTK's opaque
    // suggested/destructive buttons. Neutral palettes keep their parent
    // plane and receive only the translucent Adwaita state tint.
    // The default button carries the accent pair (Style::drawPanelButtonCommandPrimitive),
    // whose label can equal the window's text.
    const bool opaqueSemanticButton =
        !flat && (defaultButton || (colorDifference(buttonColor, parentSurface) > 48 && colorDifference(buttonTextColor, parentTextColor) > 48));
    // Under depth a plain button is an object above its plane and wears the
    // palette's button colour, which BigStyle sets lighter than the plane.
    const bool raisedFace = !flat && AdwaitaMetrics::functionalDepthEnabled();
    // A moulded face is its plane, shaped by its shadows alone. A toolbar's
    // keeps no face of its own, so the bar's light shows through it.
    // Under high contrast the relief steps aside for the ring, as in GTK.
    const bool moulded = AdwaitaMetrics::mouldedDepth() && !AdwaitaMetrics::highContrast();
    const AdwaitaMetrics::Mould mould = AdwaitaMetrics::mould(toolBarButton);
    const QColor faceColor = moulded && !opaqueSemanticButton ? parentSurface : buttonColor;
    painter->save();
    if (!enabled) {
        painter->setOpacity(painter->opacity() * AdwaitaMetrics::disabledOpacity(flat, checked));
    }
    if (tonal) {
        qreal overlayMix = AdwaitaMetrics::TonalHoverMix * hoverProgress;
        overlayMix += (AdwaitaMetrics::TonalPressedMix - overlayMix) * pressedProgress;
        bgBrush = KColorUtils::mix(buttonColor, buttonTextColor, overlayMix);
        penBrush = alphaColor(focusColor(activePalette), focusProgress);
    } else if (flat) {
        qreal overlayAlpha;
        if (checked) {
            overlayAlpha =
                AdwaitaMetrics::SelectedOverlayAlpha + (AdwaitaMetrics::SelectedHoverOverlayAlpha - AdwaitaMetrics::SelectedOverlayAlpha) * hoverProgress;
            overlayAlpha += (AdwaitaMetrics::SelectedPressedOverlayAlpha - overlayAlpha) * pressedProgress;
        } else {
            overlayAlpha = AdwaitaMetrics::HoverOverlayAlpha * hoverProgress;
            overlayAlpha += (AdwaitaMetrics::PressedOverlayAlpha - overlayAlpha) * pressedProgress;
        }
        bgBrush = alphaColor(buttonTextColor, overlayAlpha);
        penBrush = alphaColor(focusColor(activePalette), focusProgress);
    } else {
        qreal overlayMix;
        // Under depth the relief shapes the raised face, and an accent face
        // rests in the accent as GTK's suggested-action does, whose label was
        // measured on it; hover and pressed keep their overlays as state.
        const qreal restingMix = AdwaitaMetrics::functionalDepthEnabled() || opaqueSemanticButton ? 0.0 : AdwaitaMetrics::ButtonFillMix;
        if (checked) {
            overlayMix = AdwaitaMetrics::ButtonCheckedMix + (AdwaitaMetrics::ButtonCheckedHoverMix - AdwaitaMetrics::ButtonCheckedMix) * hoverProgress;
            overlayMix += (AdwaitaMetrics::ButtonCheckedPressedMix - overlayMix) * pressedProgress;
        } else {
            overlayMix = restingMix + (AdwaitaMetrics::ButtonHoverMix - restingMix) * hoverProgress;
            overlayMix += (AdwaitaMetrics::ButtonPressedMix - overlayMix) * pressedProgress;
        }
        if (opaqueSemanticButton || raisedFace) {
            bgBrush = KColorUtils::mix(faceColor, buttonTextColor, overlayMix);
        } else {
            bgBrush = alphaColor(buttonTextColor, overlayMix);
        }
        penBrush = alphaColor(focusColor(activePalette), focusProgress);
    }

    const bool depth = AdwaitaMetrics::functionalDepthEnabled() && !AdwaitaMetrics::highContrast();
    if (!flat && focusProgress <= 0) {
        // Under depth the ring is part of the relief. Under high contrast
        // every button wears one, opaque in the weight BigStyle measured
        // against the plane, whatever face it lies on.
        if (AdwaitaMetrics::highContrast()) {
            penBrush = KColorUtils::mix(parentSurface, buttonTextColor, AdwaitaMetrics::highContrastEdge());
        } else {
            penBrush = depth || tonal ? QBrush(Qt::NoBrush) : QBrush(alphaColor(buttonTextColor, AdwaitaMetrics::ButtonBorderAlpha));
        }
    }

    const qreal roundRadius = std::max(rect.width(), rect.height()) / 2;
    const int outlineWidth = focusProgress > 0 ? AdwaitaMetrics::FocusOutlineWidth : PenWidth::Frame;
    frameRect = strokedRect(shadowedRect, outlineWidth);
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(bgBrush);
    painter->setPen(QPen(penBrush, outlineWidth));
    const qreal radius = squareButton ? 0
        : roundButton                 ? roundRadius
        : compactToolBarButton        ? AdwaitaMetrics::CompactToolButtonRadius
                                      : frameRadius(outlineWidth);
    Corners corners = AllCorners;
    if (linkedLeft) {
        corners &= ~CornersLeft;
    }
    if (linkedRight) {
        corners &= ~CornersRight;
    }
    const bool inset = down || checked;
    const qreal strength = enabled && isActiveWindow ? 1.0 : 0.5;
    // A flat button stands on a toolbar shelf, which is too shallow to cast onto.
    // A moulded face is the colour of its plane, so its shadows are all that
    // shows it, disabled or linked too.
    if (moulded && !inset && (!flat || toolBarButton)) {
        renderDepthMould(painter, frameRect, corners, radius, mould, strength);
    } else if (depth && !inset && !flat && enabled && !linkedLeft && !linkedRight) {
        renderDepthCast(painter, frameRect, corners, radius, strength);
    }
    paintRoundedFrame(painter, frameRect, corners, radius, bgBrush, painter->pen());
    if (moulded && inset) {
        renderDepthCarve(painter, frameRect, corners, radius, mould, strength);
    } else if (depth && inset) {
        renderDepthInset(painter, frameRect, corners, radius, true, strength);
    } else if (depth && !moulded) {
        renderDepthRaised(painter, frameRect, corners, radius, focusProgress <= 0, strength);
    }
    if (linkedRight) {
        painter->setPen(QPen(alphaColor(buttonTextColor, AdwaitaMetrics::ButtonBorderAlpha), PenWidth::Frame));
        painter->drawLine(QPointF(frameRect.right(), frameRect.top() + 4), QPointF(frameRect.right(), frameRect.bottom() - 4));
    }
    painter->restore();
    return;
}

//______________________________________________________________________________
namespace
{
QColor lightTone(qreal alpha)
{
    return QColor(255, 255, 255, qRound(255 * qBound(0.0, alpha, 1.0)));
}

QColor shadeTone(qreal alpha)
{
    return QColor(0, 0, 0, qRound(255 * qBound(0.0, alpha, 1.0)));
}

QColor castTone(qreal alpha)
{
    QColor tone = AdwaitaMetrics::depthRecipe().castTone;
    tone.setAlphaF(qBound(0.0, alpha, 1.0));
    return tone;
}

QColor edgeTone(qreal alpha)
{
    return AdwaitaMetrics::depthRecipe().edgeLit ? lightTone(alpha) : shadeTone(alpha);
}
}

//______________________________________________________________________________
void Renderer::paintInsetShadow(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, QPointF offset, int blur, const QColor &color) const
{
    // CSS `inset <x> <y> <blur>` under a clip to the face: the strip the face
    // loses when shifted, softened by one strip per pixel of blur.
    if (color.alpha() == 0) {
        return;
    }
    const qreal length = qAbs(offset.x()) + qAbs(offset.y());
    const QPointF unit = offset / length;
    const int count = blur + 1;
    QColor layer(color);
    layer.setAlphaF(color.alphaF() / count);
    painter->setBrush(layer);
    const qreal margin = length + blur + 1;
    const QRectF outer = rect.adjusted(-margin, -margin, margin, margin);
    for (int index = 0; index < count; ++index) {
        const qreal shift = length - blur / 2.0 + index;
        if (shift <= 0) {
            continue;
        }
        QPainterPath band;
        band.setFillRule(Qt::OddEvenFill);
        band.addRect(outer);
        band.addPath(roundedPath(rect.translated(unit * shift), corners, radius));
        painter->drawPath(band);
    }
}

//______________________________________________________________________________
void Renderer::paintCast(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, int offset, int blur, int spread, const QColor &color) const
{
    // CSS `0 <offset> <blur> <spread>`: one rounded rectangle per pixel of blur.
    const int first = spread - blur / 2;
    const int last = spread + blur / 2;
    QColor layer(color);
    layer.setAlphaF(color.alphaF() / (last - first + 1));
    painter->setBrush(layer);
    for (int grow = first; grow <= last; ++grow) {
        painter->drawPath(roundedPath(rect.adjusted(-grow, -grow, grow, grow).translated(0, offset), corners, qMax(0.0, radius + grow)));
    }
}

//______________________________________________________________________________
void Renderer::paintDepthCast(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, qreal strength) const
{
    const auto &recipe = AdwaitaMetrics::depthRecipe();
    const qreal contact = recipe.castAlpha * strength;
    if (contact <= 0) {
        return;
    }

    // Behind the face only: the face itself is translucent.
    QPainterPath outside;
    outside.setFillRule(Qt::OddEvenFill);
    outside.addRect(rect.adjusted(-16, -16, 16, 16));
    outside.addPath(roundedPath(rect, corners, radius));

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setClipPath(outside, Qt::IntersectClip);
    // A tight contact shadow and a wide ambient one with negative spread.
    paintCast(painter, rect, corners, radius, recipe.castOffset, qMax(1, recipe.castOffset), 0, castTone(qMax(0.02, contact / 3)));
    paintCast(painter, rect, corners, radius, recipe.castOffset + 1, recipe.castBlur + 4, -1, castTone(contact));
    painter->restore();
}

//______________________________________________________________________________
void Renderer::paintDepthMould(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, AdwaitaMetrics::Mould mould, qreal strength) const
{
    const auto &recipe = AdwaitaMetrics::depthRecipe();
    QPainterPath outside;
    outside.setFillRule(Qt::OddEvenFill);
    outside.addRect(rect.adjusted(-16, -16, 16, 16));
    outside.addPath(roundedPath(rect, corners, radius));

    // Light from the top left: the control throws light up and to the left of
    // it and its cast down and to the right, CSS `-o -o blur` and `o o blur`.
    const int offset = mould.offset;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setClipPath(outside, Qt::IntersectClip);
    paintCast(painter, rect.translated(-offset, 0), corners, radius, -offset, mould.blur, 0, lightTone(recipe.mouldLitAlpha * strength));
    paintCast(painter, rect.translated(offset, 0), corners, radius, offset, mould.blur, 0, castTone(recipe.castAlpha * strength));
    painter->restore();
}

//______________________________________________________________________________
void Renderer::paintDepthCarve(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, AdwaitaMetrics::Mould mould, qreal strength) const
{
    // The mould turned inward: shade under the top left edge, light along the
    // bottom right one, CSS `inset o o blur` and `inset -o -o blur`.
    const auto &recipe = AdwaitaMetrics::depthRecipe();
    const int offset = mould.offset;
    if (offset <= 0) {
        return;
    }
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setClipPath(roundedPath(rect, corners, radius), Qt::IntersectClip);
    paintInsetShadow(painter, rect, corners, radius, QPointF(offset, offset), mould.blur, castTone(recipe.castAlpha * strength));
    paintInsetShadow(painter, rect, corners, radius, QPointF(-offset, -offset), mould.blur, lightTone(recipe.mouldLitAlpha * strength));
    painter->restore();
}

//______________________________________________________________________________
void Renderer::paintDepthRaised(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, bool ring, qreal strength) const
{
    const auto &recipe = AdwaitaMetrics::depthRecipe();
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setClipPath(roundedPath(rect, corners, radius), Qt::IntersectClip);

    if (recipe.faceLit > 0 || recipe.faceShade > 0) {
        QLinearGradient face(rect.topLeft(), rect.bottomLeft());
        face.setColorAt(0, lightTone(recipe.faceLit * strength));
        if (recipe.glossStop > 0) {
            // Two stops at one position: the gloss ends on a line, and the lower
            // half brightens toward the foot with light thrown back from below.
            face.setColorAt(recipe.glossStop, lightTone(qMax(0.01, recipe.faceLit / 3) * strength));
            face.setColorAt(qMin(1.0, recipe.glossStop + 0.001), shadeTone(recipe.faceShade * strength));
            face.setColorAt(1, shadeTone(qMax(0.01, recipe.faceShade / 2) * strength));
        } else {
            face.setColorAt(0.55, lightTone(0));
            face.setColorAt(0.551, shadeTone(0));
            face.setColorAt(1, shadeTone(recipe.faceShade * strength));
        }
        painter->setBrush(face);
        painter->drawRect(rect);
    }

    // Light from above: a lit band along the top, shade along the foot.
    const qreal highlight = recipe.highlightAlpha * strength;
    const qreal shade = recipe.shadeAlpha * strength;
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, 1), 0, lightTone(highlight));
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, -1), 0, shadeTone(shade));
    painter->restore();

    if (ring) {
        renderDepthRing(painter, rect, corners, radius, recipe.ringAlpha * strength);
    }
}

//______________________________________________________________________________
void Renderer::paintDepthInset(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, bool pressed, qreal strength) const
{
    const auto &recipe = AdwaitaMetrics::depthRecipe();
    const int wall = pressed ? 3 : 2;
    const int wallReach = pressed ? 5 : 4;
    const int lip = 2;
    const int lipReach = pressed ? 4 : 3;
    // The identifying 3:1 edge is the shaded wall on a light palette and the
    // lit lip on a dark one. A muted field identifies nothing and keeps a ring.
    const bool muted = strength < 1.0;
    const qreal wallWeight = !muted && !recipe.edgeLit ? recipe.edgeAlpha : recipe.insetShadeAlpha * strength;
    const qreal lipWeight = !muted && recipe.edgeLit ? recipe.edgeAlpha : recipe.insetHighlightAlpha * strength;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setClipPath(roundedPath(rect, corners, radius), Qt::IntersectClip);
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, wall), 0, shadeTone(wallWeight));
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, wall + 1), wallReach, shadeTone(wallWeight / 2));
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, -lip), 0, lightTone(lipWeight));
    paintInsetShadow(painter, rect, corners, radius, QPointF(0, -(lip + 1)), lipReach, lightTone(lipWeight / 2));
    painter->restore();

    if (muted) {
        renderDepthRing(painter, rect, corners, radius, recipe.ringAlpha * strength);
    }
}

//______________________________________________________________________________
template<typename Paint>
void Renderer::paintCached(QPainter *painter, const QRectF &rect, qreal radius, int pad, const QString &key, Paint paint) const
{
    // Antialiased paths under a clip are outside what QPainter draws fast; a
    // pixmap, and a 3x3 patched one drawn with qDrawBorderPixmap, are inside
    // it. The relief changes along a row only within the corners, so one
    // pixmap per height serves every width: its middle column
    // stretches. Only a translated painter keeps those pixels on the device's.
    // At a fractional scale a cap would not be a whole number of device pixels.
    const QRectF area = rect.adjusted(-pad, -pad, pad, pad);
    const QRect aligned = area.toAlignedRect();
    const int cap = qCeil(radius) + 10;
    const qreal dpr = devicePixelRatio(painter);
    if (painter->transform().type() > QTransform::TxTranslate || dpr != std::round(dpr)) {
        paint(painter, rect);
        return;
    }
    if (aligned.width() < 2 * (pad + cap) + 2) {
        // Too narrow for three slices. A small one, a check box or a radio
        // button, is kept whole: there are few such sizes.
        if (aligned.width() > 64 || aligned.height() > 64) {
            paint(painter, rect);
            return;
        }
        const QPointF phase = area.topLeft() - aligned.topLeft();
        const QString wholeKey = QStringLiteral("big-style %1 %2 %3x%4 %5,%6,%7,%8 @%9")
                                     .arg(key)
                                     .arg(_cacheGeneration)
                                     .arg(aligned.width())
                                     .arg(aligned.height())
                                     .arg(phase.x())
                                     .arg(phase.y())
                                     .arg(rect.width())
                                     .arg(rect.height())
                                     .arg(dpr);
        QPixmap whole;
        if (!QPixmapCache::find(wholeKey, &whole)) {
            whole = QPixmap((QSizeF(aligned.size()) * dpr).toSize());
            whole.setDevicePixelRatio(dpr);
            whole.fill(Qt::transparent);
            QPainter cached(&whole);
            cached.translate(-aligned.topLeft());
            paint(&cached, rect);
            cached.end();
            QPixmapCache::insert(wholeKey, whole);
        }
        painter->drawPixmap(aligned.topLeft(), whole);
        return;
    }

    // A rect as tall as this one, narrow, with both its edges on the same
    // fractions of a pixel as this one's.
    const qreal left = area.left() - aligned.left();
    const qreal rightPhase = (rect.right() + pad) - std::floor(rect.right() + pad);
    const qreal narrowRight = std::ceil(left + 2 * (pad + cap) + 1) + rightPhase;
    const QRectF narrow(QPointF(left + pad, area.top() - aligned.top() + pad), QPointF(narrowRight - pad, area.bottom() - aligned.top() - pad));
    const int width = qCeil(narrowRight);
    const int middle = qFloor(left) + pad + cap + 1;

    const QString fullKey = QStringLiteral("big-style %1 %2 h%3 %4,%5,%6 @%7")
                                .arg(key)
                                .arg(_cacheGeneration)
                                .arg(aligned.height())
                                .arg(left)
                                .arg(narrow.top())
                                .arg(rightPhase)
                                .arg(dpr);
    QPixmap pixmap;
    if (!QPixmapCache::find(fullKey, &pixmap)) {
        pixmap = QPixmap((QSizeF(width, aligned.height()) * dpr).toSize());
        pixmap.setDevicePixelRatio(dpr);
        pixmap.fill(Qt::transparent);
        QPainter cached(&pixmap);
        paint(&cached, narrow);
        cached.end();
        QPixmapCache::insert(fullKey, pixmap);
    }

    // The source is in the pixmap's device pixels, the target in the painter's.
    const QMargins margins(middle, 0, width - middle - 1, 0);
    const int scale = qRound(dpr);
    painter->save();
    painter->setRenderHint(QPainter::SmoothPixmapTransform, false);
    qDrawBorderPixmap(painter, aligned, margins, pixmap, QRect(QPoint(), pixmap.size()), margins * scale, QTileRules(Qt::StretchTile));
    painter->restore();
}

//______________________________________________________________________________
void Renderer::paintRoundedFrame(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, const QBrush &fill, const QPen &outline) const
{
    const bool antialias = painter->testRenderHint(QPainter::Antialiasing);
    const auto draw = [&](QPainter *target, const QRectF &shape) {
        target->setRenderHint(QPainter::Antialiasing, antialias);
        target->setBrush(fill);
        target->setPen(outline);
        if (corners == AllCorners) {
            target->drawRoundedRect(shape, radius, radius);
        } else {
            target->drawPath(roundedPath(shape, corners, radius));
        }
    };
    // A frame of plain colours under a pen no wider than a few pixels is the
    // same along a row between its corners; anything else is drawn as it comes.
    const bool plainFill = fill.style() == Qt::NoBrush || fill.style() == Qt::SolidPattern;
    const bool plainPen =
        outline.style() == Qt::NoPen || (outline.style() == Qt::SolidLine && outline.brush().style() == Qt::SolidPattern && outline.widthF() <= 4);
    if (!plainFill || !plainPen) {
        draw(painter, rect);
        return;
    }
    const QString key = QStringLiteral("frame %1 %2 %3 %4 %5 %6 %7")
                            .arg(int(corners))
                            .arg(radius)
                            .arg(fill.style() == Qt::NoBrush ? 0 : fill.color().rgba())
                            .arg(outline.style() == Qt::NoPen ? 0 : outline.color().rgba())
                            .arg(outline.style() == Qt::NoPen ? 0 : outline.widthF())
                            .arg(antialias)
                            .arg(int(outline.style()));
    paintCached(painter, rect, radius, 3, key, draw);
}

//______________________________________________________________________________
void Renderer::renderEntryFrame(QPainter *painter, const QRectF &rect, const QColor &surface, const QColor &background, const QPen &outline, bool enabled) const
{
    const qreal radius = AdwaitaMetrics::frameRadius();
    QRectF frameRect(rect);
    qreal frameRadius = radius;
    if (outline.style() != Qt::NoPen) {
        frameRect = strokedRect(frameRect, outline.widthF());
        frameRadius = qMax(0.0, radius - outline.widthF() / 2.0);
    }
    const qreal opacity = enabled ? 1.0 : AdwaitaMetrics::DisabledOpacity;

    // The surface fills the rounded field; over it the field's own fill and,
    // with focus, its ring.
    const QString key = QStringLiteral("entry %1 %2 %3 %4 %5 %6")
                            .arg(surface.rgba())
                            .arg(background.rgba())
                            .arg(outline.style() == Qt::NoPen ? 0 : outline.color().rgba())
                            .arg(outline.style() == Qt::NoPen ? 0 : outline.widthF())
                            .arg(opacity)
                            .arg(radius);
    paintCached(painter, rect, radius, 1, key, [&](QPainter *target, const QRectF &field) {
        target->save();
        target->setRenderHint(QPainter::Antialiasing, true);
        target->setPen(Qt::NoPen);
        target->setBrush(surface);
        target->drawRoundedRect(field, radius, radius);
        target->setOpacity(target->opacity() * opacity);
        target->setBrush(background);
        target->setPen(outline);
        const QRectF ring =
            field.adjusted(frameRect.left() - rect.left(), frameRect.top() - rect.top(), frameRect.right() - rect.right(), frameRect.bottom() - rect.bottom());
        target->drawRoundedRect(ring, frameRadius, frameRadius);
        target->restore();
    });

    if (AdwaitaMetrics::functionalDepthEnabled()) {
        painter->save();
        painter->setOpacity(painter->opacity() * opacity);
        renderDepthInset(painter, frameRect, AllCorners, frameRadius, false, enabled ? 1.0 : 0.5);
        painter->restore();
    }
}

//______________________________________________________________________________
void Renderer::renderDepthCast(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, qreal strength) const
{
    const QString key = QStringLiteral("cast %1 %2 %3").arg(int(corners)).arg(radius).arg(strength);
    paintCached(painter, rect, radius, 16, key, [&](QPainter *target, const QRectF &face) {
        paintDepthCast(target, face, corners, radius, strength);
    });
}

//______________________________________________________________________________
void Renderer::renderDepthMould(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, AdwaitaMetrics::Mould mould, qreal strength) const
{
    const QString key = QStringLiteral("mould %1 %2 %3 %4 %5").arg(int(corners)).arg(radius).arg(strength).arg(mould.offset).arg(mould.blur);
    paintCached(painter, rect, radius, 16, key, [&](QPainter *target, const QRectF &face) {
        paintDepthMould(target, face, corners, radius, mould, strength);
    });
}

//______________________________________________________________________________
void Renderer::renderDepthCarve(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, AdwaitaMetrics::Mould mould, qreal strength) const
{
    const QString key = QStringLiteral("carve %1 %2 %3 %4 %5").arg(int(corners)).arg(radius).arg(strength).arg(mould.offset).arg(mould.blur);
    paintCached(painter, rect, radius, 1, key, [&](QPainter *target, const QRectF &face) {
        paintDepthCarve(target, face, corners, radius, mould, strength);
    });
}

//______________________________________________________________________________
void Renderer::renderDepthRaised(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, bool ring, qreal strength) const
{
    const QString key = QStringLiteral("raised %1 %2 %3 %4").arg(int(corners)).arg(radius).arg(strength).arg(ring);
    paintCached(painter, rect, radius, 1, key, [&](QPainter *target, const QRectF &face) {
        paintDepthRaised(target, face, corners, radius, ring, strength);
    });
}

//______________________________________________________________________________
void Renderer::renderDepthInset(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, bool pressed, qreal strength) const
{
    const QString key = QStringLiteral("inset %1 %2 %3 %4").arg(int(corners)).arg(radius).arg(strength).arg(pressed);
    paintCached(painter, rect, radius, 1, key, [&](QPainter *target, const QRectF &face) {
        paintDepthInset(target, face, corners, radius, pressed, strength);
    });
}

//______________________________________________________________________________
void Renderer::renderDepthRing(QPainter *painter, const QRectF &rect, Corners corners, qreal radius, qreal alpha) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    // The face rect already sits on pixel centres: a one pixel pen along it
    // covers exactly the boundary row. Insetting it again splits the line
    // over two half-lit rows and halves its contrast.
    painter->setPen(QPen(edgeTone(alpha), PenWidth::Frame));
    painter->drawPath(roundedPath(rect, corners, radius));
    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderLayoutCard(QPainter *painter, const QRectF &rect, Corners outer, const QColor &fill, bool floating, bool replace) const
{
    const auto &layout = AdwaitaMetrics::layoutRecipe();
    // Inset, the corners stay concentric.
    const auto cardPath = [&](qreal inset) {
        const QRectF r = rect.adjusted(inset, inset, -inset, -inset);
        const auto diameter = [&](Corner corner) {
            return 2 * qMax(0.0, (outer & corner ? layout.radius : layout.innerRadius) - inset);
        };
        const qreal topLeft = diameter(CornerTopLeft);
        const qreal topRight = diameter(CornerTopRight);
        const qreal bottomRight = diameter(CornerBottomRight);
        const qreal bottomLeft = diameter(CornerBottomLeft);
        QPainterPath path;
        path.moveTo(r.left() + topLeft / 2, r.top());
        path.arcTo(QRectF(r.right() - topRight, r.top(), topRight, topRight), 90, -90);
        path.arcTo(QRectF(r.right() - bottomRight, r.bottom() - bottomRight, bottomRight, bottomRight), 0, -90);
        path.arcTo(QRectF(r.left(), r.bottom() - bottomLeft, bottomLeft, bottomLeft), 270, -90);
        path.arcTo(QRectF(r.left(), r.top(), topLeft, topLeft), 180, -90);
        path.closeSubpath();
        return path;
    };
    const QPainterPath card = cardPath(0);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);

    // The shadow falls only where the card does not, as the fill may be translucent.
    QPainterPath outside;
    outside.setFillRule(Qt::OddEvenFill);
    outside.addRect(
        rect.adjusted(-AdwaitaMetrics::LayoutCastBlur, -AdwaitaMetrics::LayoutCastBlur, AdwaitaMetrics::LayoutCastBlur, AdwaitaMetrics::LayoutCastBlur));
    outside.addPath(card);
    painter->save();
    painter->setClipPath(outside, Qt::IntersectClip);
    if (floating) {
        paintCast(painter,
                  rect.translated(AdwaitaMetrics::LayoutCastX, 0),
                  AllCorners,
                  layout.radius,
                  AdwaitaMetrics::LayoutCastY,
                  AdwaitaMetrics::LayoutCastBlur,
                  0,
                  QColor(0, 0, 0, qRound(255 * layout.cast)));
    } else {
        paintCast(painter, rect, AllCorners, layout.radius, 1, 3, 0, QColor(0, 0, 0, qRound(255 * AdwaitaMetrics::LayoutShadowAlpha)));
    }
    painter->restore();

    if (replace) {
        painter->setCompositionMode(QPainter::CompositionMode_Source);
    }
    painter->setBrush(fill);
    painter->drawPath(card);

    if (floating) {
        painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
        const bool dark = qGray(fill.rgb()) < 128;
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(lightTone(dark ? AdwaitaMetrics::LayoutRingDarkAlpha : AdwaitaMetrics::LayoutRingLightAlpha), PenWidth::Frame));
        painter->drawPath(cardPath(0.5));
    }
    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderDepthShelf(QPainter *painter, const QRectF &rect) const
{
    // The light falls across the top of the bar over a fixed distance, so a
    // tall toolbar is the ramp and then its plane. A style primitive cannot
    // paint outside its widget, so the fold sits on the bar's last row.
    const auto &recipe = AdwaitaMetrics::depthRecipe();
    painter->save();
    // A translucent window is painted with CompositionMode_Source, which would
    // replace the bar's fill with the sweep's faint tones.
    painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter->setPen(Qt::NoPen);
    QLinearGradient sweep(rect.topLeft(), rect.topLeft() + QPointF(0, AdwaitaMetrics::DepthSweepReach));
    sweep.setColorAt(0, lightTone(recipe.sweepLit));
    sweep.setColorAt(1, shadeTone(recipe.sweepShade));
    painter->setBrush(sweep);
    painter->drawRect(rect);
    painter->setBrush(edgeTone(recipe.foldAlpha));
    painter->drawRect(QRectF(rect.left(), rect.bottom() - 1, rect.width(), 1));
    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderTabWidgetFrame(QPainter *painter, const QRectF &rect, const QColor &color, const QColor &outline, Corners corners) const
{
    painter->setRenderHint(QPainter::Antialiasing);

    QRectF frameRect(rect.adjusted(1, 1, -1, -1));
    qreal radius(frameRadius(PenWidth::NoPen));

    // set pen
    if (outline.isValid()) {
        painter->setPen(outline);
        frameRect = strokedRect(frameRect);
        radius = frameRadiusForNewPenWidth(radius, PenWidth::Frame);

    } else {
        painter->setPen(Qt::NoPen);
    }

    // set brush
    if (color.isValid()) {
        painter->setBrush(color);
    } else {
        painter->setBrush(Qt::NoBrush);
    }

    // render
    QPainterPath path(roundedPath(frameRect, corners, radius));
    painter->drawPath(path);
}

//______________________________________________________________________________
void Renderer::renderSelection(QPainter *painter, const QRectF &rect, const QColor &color, qreal radiusOverride) const
{
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(color);
    const qreal radius = radiusOverride >= 0 ? radiusOverride : AdwaitaMetrics::selectionRadius();
    painter->drawRoundedRect(rect, radius, radius);
}

//______________________________________________________________________________
void Renderer::renderSeparator(QPainter *painter, const QRectF &rect, const QColor &color, bool vertical) const
{
    painter->setRenderHint(QPainter::Antialiasing, false);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(color);

    if (vertical) {
        painter->translate(rect.width() / 2, 0);
        painter->drawLine(rect.topLeft(), rect.bottomLeft());

    } else {
        painter->translate(0, rect.height() / 2);
        painter->drawLine(rect.topLeft(), rect.topRight());
    }
}

//______________________________________________________________________________
QColor Renderer::popoverOutline(const QPalette &palette) const
{
    if (KColorUtils::luma(palette.color(QPalette::Button)) < 0.5) {
        return alphaColor(palette.color(QPalette::WindowText), AdwaitaMetrics::DarkPopoverEdgeAlpha);
    }
    return shadowColor(palette, AdwaitaMetrics::PopoverBorderAlpha);
}

//______________________________________________________________________________
QColor Renderer::markRingColor(const QPalette &palette, bool on, bool mouseOver, bool neutralHighlight, bool sunken) const
{
    if (neutralHighlight) {
        return neutralText(palette);
    }
    if (on) {
        return palette.color(AccentRole);
    }
    qreal alpha = AdwaitaMetrics::MarkRingAlpha;
    if (sunken) {
        alpha = AdwaitaMetrics::MarkRingPressedAlpha;
    } else if (mouseOver) {
        alpha = AdwaitaMetrics::MarkRingHoverAlpha;
    }
    auto ring = palette.color(QPalette::WindowText);
    ring.setAlphaF(AdwaitaMetrics::edgeAlpha(alpha));
    return ring;
}

//______________________________________________________________________________
void Renderer::renderCheckBoxBackground(QPainter *painter,
                                        const QRectF &rect,
                                        const QPalette &palette,
                                        CheckBoxState state,
                                        bool mouseOver,
                                        bool neutalHighlight,
                                        bool sunken,
                                        qreal animation) const
{
    painter->save();

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    // copy rect
    QRectF frameRect(rect);
    frameRect = strokedRect(frameRect);

    auto transparent = neutalHighlight ? neutralText(palette) : palette.color(AccentRole);
    transparent.setAlphaF(highlightBackgroundAlpha);

    const QColor ring = markRingColor(palette, state == CheckOn || state == CheckPartial, mouseOver, neutalHighlight, sunken);
    painter->setPen(sunken && state == CheckOff ? Qt::NoPen : QPen(ring, 2));

    const auto radius = AdwaitaMetrics::checkBoxRadius();
    QColor adwaitaAccent = accentSource(palette).color(QPalette::Active, AccentRole);
    if (palette.currentColorGroup() == QPalette::Disabled) {
        adwaitaAccent = KColorUtils::mix(palette.color(QPalette::Active, QPalette::Base), adwaitaAccent, AdwaitaMetrics::DisabledOpacity);
    }

    switch (state) {
    case CheckOff: {
        auto surface = palette.color(QPalette::Base);
        if (mouseOver || sunken) {
            auto overlay = palette.color(QPalette::WindowText);
            overlay.setAlphaF(sunken ? AdwaitaMetrics::PressedOverlayAlpha : AdwaitaMetrics::HoverOverlayAlpha);
            surface = KColorUtils::overlayColors(surface, overlay);
        }
        painter->setBrush(surface);
    }
        paintRoundedFrame(painter, frameRect, AllCorners, radius, painter->brush(), painter->pen());
        break;

    case CheckPartial:
    case CheckOn: {
        if (sunken) {
            adwaitaAccent = KColorUtils::overlayColors(adwaitaAccent, shadowColor(palette, AdwaitaMetrics::SliderShadowAlpha));
        } else if (mouseOver) {
            auto overlay = palette.color(QPalette::HighlightedText);
            overlay.setAlphaF(AdwaitaMetrics::SelectedOverlayAlpha);
            adwaitaAccent = KColorUtils::overlayColors(adwaitaAccent, overlay);
        }
        painter->setBrush(adwaitaAccent);
    }
        paintRoundedFrame(painter, frameRect, AllCorners, radius, painter->brush(), painter->pen());
        break;

    case CheckAnimated: {
        // The resting unchecked ring, fading out as the accent fills in.
        auto animatedOutline = markRingColor(palette, false, mouseOver, neutalHighlight, false);
        animatedOutline.setAlphaF(animatedOutline.alphaF() * (1 - animation));
        painter->setPen(QPen(animatedOutline, 2));
        // From the unchecked surface to the accent, never through the background.
        painter->setBrush(KColorUtils::mix(palette.color(QPalette::Base), adwaitaAccent, animation));
    }
        paintRoundedFrame(painter, frameRect, AllCorners, radius, painter->brush(), painter->pen());
        break;
    }

    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderCheckBox(QPainter *painter, const QRectF &rect, const QPalette &palette, CheckBoxState state, CheckBoxState target, qreal animation) const
{
    painter->save();

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    // copy rect and radius
    QRectF frameRect(rect);

    // check
    auto leftPoint = frameRect.center();
    leftPoint.setX(frameRect.left() + 3.5);

    auto bottomPoint = frameRect.center();
    bottomPoint.setX(bottomPoint.x() - 1.5);
    bottomPoint.setY(frameRect.bottom() - 4);

    auto rightPoint = frameRect.center();
    rightPoint.setX(rightPoint.x() + 5.5);
    rightPoint.setY(frameRect.top() + 4.5);

    QPainterPath path;
    path.moveTo(leftPoint);
    path.lineTo(bottomPoint);
    path.lineTo(rightPoint);

    // dots
    auto centerDot = QRectF(frameRect.center(), QSize(2, 2));
    centerDot.adjust(-1, -1, -1, -1);
    auto leftDot = centerDot.adjusted(-4, 0, -4, 0);
    auto rightDot = centerDot.adjusted(4, 0, 4, 0);

    painter->setPen(Qt::transparent);
    painter->setBrush(Qt::transparent);

    QColor adwaitaMark = accentForeground(accentSource(palette), QPalette::Active);
    if (palette.currentColorGroup() == QPalette::Disabled) {
        adwaitaMark.setAlphaF(0.5);
    }
    auto checkPen = QPen(QBrush(adwaitaMark), PenWidth::Frame * 2);
    checkPen.setJoinStyle(Qt::MiterJoin);

    switch (state) {
    case CheckOff:
        break;
    case CheckOn:
        painter->setPen(checkPen);
        painter->drawPath(path);
        break;
    case CheckPartial: {
        painter->setBrush(adwaitaMark);
        painter->drawRoundedRect(frameRect.adjusted(4, frameRect.height() / 2 - 2, -4, -(frameRect.height() / 2 - 2)), 2, 2);
    } break;
    case CheckAnimated:
        checkPen.setDashPattern({path.length() * animation, path.length()});

        switch (target) {
        case CheckOff:
            break;
        case CheckOn:
            painter->setPen(checkPen);
            painter->drawPath(path);
            break;
        case CheckPartial:
            if (animation >= 3.0 / 3.0) {
                painter->drawRect(rightDot);
            }
            if (animation >= 2.0 / 3.0) {
                painter->drawRect(centerDot);
            }
            if (animation >= 1.0 / 3.0) {
                painter->drawRect(leftDot);
            }
            break;
        case CheckAnimated:
            break;
        }
        break;
    }

    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderRadioButtonBackground(QPainter *painter,
                                           const QRectF &rect,
                                           const QPalette &palette,
                                           RadioButtonState state,
                                           bool mouseOver,
                                           bool neutalHighlight,
                                           bool sunken,
                                           qreal animation) const
{
    painter->save();

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    // copy rect
    QRectF frameRect(rect);
    frameRect.adjust(0.5, 0.5, -0.5, -0.5);

    auto transparent = neutalHighlight ? neutralText(palette) : palette.color(AccentRole);
    transparent.setAlphaF(highlightBackgroundAlpha);
    QColor adwaitaAccent = accentSource(palette).color(QPalette::Active, AccentRole);
    if (palette.currentColorGroup() == QPalette::Disabled) {
        adwaitaAccent = KColorUtils::mix(palette.color(QPalette::Active, QPalette::Base), adwaitaAccent, AdwaitaMetrics::DisabledOpacity);
    }

    const QColor ring = markRingColor(palette, state == RadioOn, mouseOver, neutalHighlight, sunken);
    painter->setPen(sunken && state == RadioOff ? Qt::NoPen : QPen(ring, 2));

    switch (state) {
    case RadioOff: {
        auto surface = palette.color(QPalette::Base);
        if (mouseOver || sunken) {
            auto overlay = palette.color(QPalette::WindowText);
            overlay.setAlphaF(sunken ? AdwaitaMetrics::PressedOverlayAlpha : AdwaitaMetrics::HoverOverlayAlpha);
            surface = KColorUtils::overlayColors(surface, overlay);
        }
        painter->setBrush(surface);
    }
        paintRoundedFrame(painter, frameRect, AllCorners, frameRect.width() / 2, painter->brush(), painter->pen());
        break;
    case RadioOn: {
        if (sunken) {
            adwaitaAccent = KColorUtils::overlayColors(adwaitaAccent, shadowColor(palette, AdwaitaMetrics::SliderShadowAlpha));
        } else if (mouseOver) {
            auto overlay = palette.color(QPalette::HighlightedText);
            overlay.setAlphaF(AdwaitaMetrics::SelectedOverlayAlpha);
            adwaitaAccent = KColorUtils::overlayColors(adwaitaAccent, overlay);
        }
        painter->setBrush(adwaitaAccent);
    }
        paintRoundedFrame(painter, frameRect, AllCorners, frameRect.width() / 2, painter->brush(), painter->pen());
        break;
    case RadioAnimated: {
        // The resting unchecked ring, fading out as the accent fills in.
        auto animatedOutline = markRingColor(palette, false, mouseOver, neutalHighlight, false);
        animatedOutline.setAlphaF(animatedOutline.alphaF() * (1 - animation));
        painter->setPen(QPen(animatedOutline, 2));
        // From the unchecked surface to the accent, never through the background.
        painter->setBrush(KColorUtils::mix(palette.color(QPalette::Base), adwaitaAccent, animation));
    }
        paintRoundedFrame(painter, frameRect, AllCorners, frameRect.width() / 2, painter->brush(), painter->pen());
        break;
    }

    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderRadioButton(QPainter *painter, const QRectF &rect, const QPalette &palette, RadioButtonState state, qreal animation) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // copy rect
    QRectF frameRect(rect);
    frameRect.adjust(1, 1, -1, -1);

    QColor adwaitaMark = accentForeground(accentSource(palette), QPalette::Active);
    if (palette.currentColorGroup() == QPalette::Disabled) {
        adwaitaMark.setAlphaF(0.5);
    }
    painter->setBrush(QBrush(adwaitaMark));
    painter->setPen(Qt::NoPen);

    const int radius = 4;
    const QPointF center = frameRect.center();

    // mark
    switch (state) {
    case RadioOn:
        painter->drawEllipse(center, radius, radius);
        break;
    case RadioAnimated: {
        const qreal animationRadius = radius * animation;
        painter->drawEllipse(center, animationRadius, animationRadius);
        break;
    }
    default:
        break;
    }

    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderSliderGroove(QPainter *painter, const QRectF &rect, const QColor &fg) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    QRectF baseRect(rect);
    baseRect.adjust(0.5, 0.5, -0.5, -0.5);
    qreal radius;
    if (AdwaitaMetrics::frameRadius() < 0.4) {
        radius = 0;
    } else {
        radius = 0.5 * AdwaitaMetrics::SliderGrooveThickness;
    }

    if (fg.isValid()) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(fg);
        painter->drawRoundedRect(baseRect, radius, radius);
    }
    return;
}

//______________________________________________________________________________
void Renderer::renderDialGroove(QPainter *painter, const QRectF &rect, const QColor &fg, qreal first, qreal last) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF baseRect(rect);

    // content
    if (fg.isValid()) {
        const qreal penWidth(AdwaitaMetrics::SliderGrooveThickness);
        const QRectF grooveRect(rect.adjusted(penWidth / 2, penWidth / 2, -penWidth / 2, -penWidth / 2));

        // setup angles
        const int angleStart(first * 180 * 16 / M_PI);
        const int angleSpan((last - first) * 180 * 16 / M_PI);
        painter->setPen(QPen(fg, penWidth, Qt::SolidLine, Qt::RoundCap));
        painter->setBrush(Qt::NoBrush);
        painter->drawArc(grooveRect, angleStart, angleSpan);
        return;
    }
}

//______________________________________________________________________________
void Renderer::initSliderStyleOption(const QSlider *slider, QStyleOptionSlider *option) const
{
    option->initFrom(slider);
    option->subControls = QStyle::SC_None;
    option->activeSubControls = QStyle::SC_None;
    option->orientation = slider->orientation();
    option->maximum = slider->maximum();
    option->minimum = slider->minimum();
    option->tickPosition = slider->tickPosition();
    option->tickInterval = slider->tickInterval();
    option->upsideDown = (slider->orientation() == Qt::Horizontal) //
        ? (slider->invertedAppearance() != (option->direction == Qt::RightToLeft))
        : (!slider->invertedAppearance());
    option->direction = Qt::LeftToRight; // we use the upsideDown option instead
    option->sliderPosition = slider->sliderPosition();
    option->sliderValue = slider->value();
    option->singleStep = slider->singleStep();
    option->pageStep = slider->pageStep();
    if (slider->orientation() == Qt::Horizontal) {
        option->state |= QStyle::State_Horizontal;
    }
    // Can't fetch activeSubControls, because it's private API
}

//______________________________________________________________________________
QRectF Renderer::pathForSliderHandleFocusFrame(QPainterPath &focusFramePath, const QRectF &rect, int hmargin, int vmargin) const
{
    // Mimics path and adjustments of renderSliderHandle
    QRectF frameRect(rect);
    frameRect.translate(hmargin, vmargin);
    frameRect.adjust(1, 1, -1, -1);
    frameRect = strokedRect(frameRect);
    focusFramePath.addEllipse(frameRect);
    frameRect.adjust(-hmargin, -vmargin, hmargin, vmargin);
    focusFramePath.addEllipse(frameRect);
    return frameRect;
}

//______________________________________________________________________________
void Renderer::renderSliderHandle(QPainter *painter, const QRectF &rect, const QColor &color, const QColor &outline, const QColor &shadow, bool sunken) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    // copy rect
    QRectF frameRect(rect);
    // shadow
    if (!sunken) {
        renderEllipseShadow(painter, frameRect, shadow);
    }

    // set pen
    if (outline.isValid()) {
        painter->setPen(QPen(outline, PenWidth::Frame));
        frameRect = strokedRect(frameRect);

    } else {
        painter->setPen(Qt::NoPen);
    }

    // set brush
    if (color.isValid()) {
        painter->setBrush(color);
    } else {
        painter->setBrush(Qt::NoBrush);
    }

    // render
    painter->drawEllipse(frameRect);
}

//______________________________________________________________________________
void Renderer::renderProgressBarGroove(QPainter *painter, const QRectF &rect, const QColor &fg, const QColor &bg) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    QRectF baseRect(rect);
    baseRect.adjust(0.5, 0.5, -0.5, -0.5);
    qreal radius;
    if (AdwaitaMetrics::frameRadius() < 0.4) {
        radius = 0;
    } else {
        radius = 0.5 * Metrics::ProgressBar_Thickness;
    }

    // content
    if (fg.isValid()) {
        QColor outline(fg);
        outline.setAlphaF(frameIntensityBias());
        painter->setPen(QPen(outline, PenWidth::Frame));
        painter->setBrush(KColorUtils::overlayColors(bg, alphaColor(fg, 0.7)));
        painter->drawRoundedRect(baseRect, radius, radius);
    }
}

//______________________________________________________________________________
void Renderer::renderProgressBarBusyContents(QPainter *painter,
                                             const QRectF &rect,
                                             const QColor &first,
                                             const QColor &second,
                                             bool horizontal,
                                             bool reverse,
                                             int progress) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF baseRect(rect);
    qreal radius;
    if (AdwaitaMetrics::frameRadius() < 0.4) {
        radius = 0;
    } else {
        radius = 0.5 * Metrics::ProgressBar_Thickness;
    }

    // setup brush
    QPixmap pixmap(horizontal ? 2 * Metrics::ProgressBar_BusyIndicatorSize : 1, horizontal ? 1 : 2 * Metrics::ProgressBar_BusyIndicatorSize);
    pixmap.fill(second);
    if (horizontal) {
        QPainter painter(&pixmap);
        painter.setBrush(first);
        painter.setPen(Qt::NoPen);

        progress %= 2 * Metrics::ProgressBar_BusyIndicatorSize;
        if (reverse) {
            progress = 2 * Metrics::ProgressBar_BusyIndicatorSize - progress - 1;
        }
        painter.drawRect(QRect(0, 0, Metrics::ProgressBar_BusyIndicatorSize, 1).translated(progress, 0));

        if (progress > Metrics::ProgressBar_BusyIndicatorSize) {
            painter.drawRect(QRect(0, 0, Metrics::ProgressBar_BusyIndicatorSize, 1).translated(progress - 2 * Metrics::ProgressBar_BusyIndicatorSize, 0));
        }

    } else {
        QPainter painter(&pixmap);
        painter.setBrush(first);
        painter.setPen(Qt::NoPen);

        progress %= 2 * Metrics::ProgressBar_BusyIndicatorSize;
        progress = 2 * Metrics::ProgressBar_BusyIndicatorSize - progress - 1;
        painter.drawRect(QRect(0, 0, 1, Metrics::ProgressBar_BusyIndicatorSize).translated(0, progress));

        if (progress > Metrics::ProgressBar_BusyIndicatorSize) {
            painter.drawRect(QRect(0, 0, 1, Metrics::ProgressBar_BusyIndicatorSize).translated(0, progress - 2 * Metrics::ProgressBar_BusyIndicatorSize));
        }
    }

    painter->setPen(Qt::NoPen);
    painter->setBrush(pixmap);
    painter->drawRoundedRect(baseRect, radius, radius);
}

//______________________________________________________________________________
void Renderer::renderScrollBarHandle(QPainter *painter, const QRectF &rect, const QColor &fg) const
{
    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF baseRect(rect);

    qreal radius;
    if (AdwaitaMetrics::frameRadius() < 0.4) {
        radius = 0;
    } else {
        radius = 0.5 * std::min({baseRect.width(), baseRect.height()});
    }

    if (fg.isValid()) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(fg);
        painter->drawRoundedRect(baseRect, radius, radius);
    }
    return;
}

void Renderer::renderScrollBarGroove(QPainter *painter, const QRectF &rect, const QColor &color) const
{
    // check for negative size, possible with squeezed controls
    if (!rect.isValid()) {
        return;
    }

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF baseRect(rect);
    qreal radius;
    if (AdwaitaMetrics::frameRadius() < 0.4) {
        radius = 0;
    } else {
        radius = 0.5 * std::min({baseRect.width(), baseRect.height()});
    }

    if (color.isValid()) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(color);
        painter->drawRoundedRect(baseRect, radius, radius);
    }
    return;
}

//______________________________________________________________________________
void Renderer::renderScrollBarBorder(QPainter *painter, const QRectF &rect, const QColor &color) const
{
    // content
    if (color.isValid()) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(color);
        painter->drawRect(rect);
    }
}

//______________________________________________________________________________
void Renderer::renderTabBarTab(QPainter *painter,
                               const QRectF &rect,
                               const QPalette &palette,
                               const TabState &stateProperties,
                               Corners corners,
                               qreal hoverAnimation,
                               qreal pressedAnimation,
                               qreal focusAnimation) const
{
    bool enabled = stateProperties.enabled;
    bool visualFocus = stateProperties.visualFocus;
    bool hovered = stateProperties.hovered;
    bool down = stateProperties.down;
    bool selected = stateProperties.selected;
    bool documentMode = stateProperties.documentMode;
    bool north = stateProperties.north;
    bool south = stateProperties.south;
    bool isFirst = stateProperties.isFirst;
    bool isRightOfSelected = stateProperties.isRightOfSelected;
    bool reverseLayout = stateProperties.reverseLayout;
    const bool hoverAnimated = hoverAnimation != AnimationData::OpacityInvalid;
    const bool pressedAnimated = pressedAnimation != AnimationData::OpacityInvalid;

    // setup painter
    painter->setRenderHint(QPainter::Antialiasing, true);
    QRectF frameRect = rect;
    QColor bgBrush;

    painter->save();
    const QColor textColor = palette.color(QPalette::WindowText);
    const qreal hoverOpacity = hoverAnimated ? hoverAnimation : (enabled && hovered ? 1.0 : 0.0);
    const qreal pressedOpacity = pressedAnimated ? pressedAnimation : (enabled && down ? 1.0 : 0.0);
    if (!enabled) {
        painter->setOpacity(painter->opacity() * AdwaitaMetrics::DisabledOpacity);
    }

    if (AdwaitaMetrics::functionalDepthEnabled()) {
        // Under depth the current tab is a raised face, as a resting button
        // is, and the others lie in the strip with only their state overlays.
        if (selected) {
            const qreal hoverMix = AdwaitaMetrics::ButtonHoverMix * hoverOpacity;
            const qreal selectedMix = hoverMix + (AdwaitaMetrics::ButtonPressedMix - hoverMix) * pressedOpacity;
            painter->setBrush(KColorUtils::mix(palette.color(QPalette::Button), textColor, selectedMix));
        } else {
            const qreal hoverAlpha = AdwaitaMetrics::HoverOverlayAlpha * hoverOpacity;
            painter->setBrush(alphaColor(textColor, hoverAlpha + (AdwaitaMetrics::PressedOverlayAlpha - hoverAlpha) * pressedOpacity));
        }
    } else if (documentMode) {
        if (selected) {
            const qreal hoverMix =
                AdwaitaMetrics::DocumentTabSelectedMix + (AdwaitaMetrics::SelectedHoverOverlayAlpha - AdwaitaMetrics::DocumentTabSelectedMix) * hoverOpacity;
            const qreal selectedMix = hoverMix + (AdwaitaMetrics::SelectedPressedOverlayAlpha - hoverMix) * pressedOpacity;
            painter->setBrush(KColorUtils::mix(palette.color(QPalette::Window), textColor, selectedMix));
        } else {
            const qreal hoverAlpha = AdwaitaMetrics::HoverOverlayAlpha * hoverOpacity;
            const qreal backgroundAlpha = hoverAlpha + (AdwaitaMetrics::PressedOverlayAlpha - hoverAlpha) * pressedOpacity;
            painter->setBrush(alphaColor(textColor, backgroundAlpha));
        }
    } else {
        if (selected) {
            const qreal hoverMix = AdwaitaMetrics::TabSelectedMix + (AdwaitaMetrics::ButtonHoverMix - AdwaitaMetrics::TabSelectedMix) * hoverOpacity;
            const qreal selectedMix = hoverMix + (AdwaitaMetrics::ButtonPressedMix - hoverMix) * pressedOpacity;
            painter->setBrush(KColorUtils::mix(palette.color(QPalette::Window), textColor, selectedMix));
        } else {
            const qreal hoverMix = AdwaitaMetrics::HoverOverlayAlpha * hoverOpacity;
            const qreal fillMix = hoverMix + (AdwaitaMetrics::PressedOverlayAlpha - hoverMix) * pressedOpacity;
            painter->setBrush(alphaColor(textColor, fillMix));
        }
    }

    const qreal focusOpacity = focusAnimation != AnimationData::OpacityInvalid ? focusAnimation : (visualFocus ? 1.0 : 0.0);
    const bool hasSubtleOutline = selected && !AdwaitaMetrics::functionalDepthEnabled();
    const int outlineWidth = focusOpacity > 0 ? AdwaitaMetrics::FocusOutlineWidth : PenWidth::Frame;
    painter->setPen(focusOpacity > 0       ? QPen(alphaColor(focusColor(palette), focusOpacity), outlineWidth)
                        : hasSubtleOutline ? QPen(alphaColor(textColor, AdwaitaMetrics::ButtonBorderAlpha), outlineWidth)
                                           : Qt::NoPen);
    if (focusOpacity > 0 || hasSubtleOutline) {
        frameRect = strokedRect(frameRect, outlineWidth);
    }
    const Corners tabCorners = documentMode ? AllCorners : corners;
    painter->drawPath(roundedPath(frameRect, tabCorners, AdwaitaMetrics::tabRadius()));
    // The current tab stands up from the strip and the others lie in it.
    const bool tabDepth = AdwaitaMetrics::functionalDepthEnabled();
    if (tabDepth && down) {
        renderDepthInset(painter, frameRect, tabCorners, AdwaitaMetrics::tabRadius(), true);
    } else if (tabDepth && selected) {
        renderDepthRaised(painter, frameRect, tabCorners, AdwaitaMetrics::tabRadius(), focusOpacity <= 0, enabled ? 1.0 : 0.5);
    }
    if (documentMode && !AdwaitaMetrics::functionalDepthEnabled() && !selected && !isFirst && !isRightOfSelected && !(hovered || down)) {
        const QColor separator = alphaColor(textColor, AdwaitaMetrics::BorderAlpha);
        painter->setPen(QPen(separator, PenWidth::Frame));
        if (north || south) {
            const qreal x = reverseLayout ? frameRect.right() : frameRect.left();
            painter->drawLine(QPointF(x, frameRect.top() + 6), QPointF(x, frameRect.bottom() - 6));
        } else {
            painter->drawLine(QPointF(frameRect.left() + 6, frameRect.top()), QPointF(frameRect.right() - 6, frameRect.top()));
        }
    }
    painter->restore();
    return;
}

//______________________________________________________________________________
void Renderer::renderArrow(QPainter *painter, const QRectF &rect, const QColor &color, ArrowOrientation orientation) const
{
    renderDisclosureArrow(painter, rect, color, orientation);
    return;
}

//______________________________________________________________________________
void Renderer::renderDisclosureArrow(QPainter *painter, const QRectF &rect, const QColor &color, ArrowOrientation orientation) const
{
    const auto center = rect.center();
    const qreal halfWidth = qMin(4.0, qMin(rect.width(), rect.height()) / 2.0);
    const qreal halfHeight = halfWidth / 2.0;
    QPainterPath path;
    switch (orientation) {
    case ArrowDown:
        path.moveTo(center.x() - halfWidth, center.y() - halfHeight);
        path.lineTo(center.x(), center.y() + halfHeight);
        path.lineTo(center.x() + halfWidth, center.y() - halfHeight);
        break;
    case ArrowLeft:
        path.moveTo(center.x() + halfHeight, center.y() - halfWidth);
        path.lineTo(center.x() - halfHeight, center.y());
        path.lineTo(center.x() + halfHeight, center.y() + halfWidth);
        break;
    case ArrowRight:
        path.moveTo(center.x() - halfHeight, center.y() - halfWidth);
        path.lineTo(center.x() + halfHeight, center.y());
        path.lineTo(center.x() - halfHeight, center.y() + halfWidth);
        break;
    case ArrowUp:
        path.moveTo(center.x() - halfWidth, center.y() + halfHeight);
        path.lineTo(center.x(), center.y() - halfHeight);
        path.lineTo(center.x() + halfWidth, center.y() + halfHeight);
        break;
    case ArrowNone:
        return;
    }
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(color, qMin(2.0, qMax(1.0, halfWidth / 2.0)), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawPath(path);
    painter->restore();
}

//______________________________________________________________________________
void Renderer::renderEllipseShadow(QPainter *painter, const QRectF &rect, const QColor &color) const
{
    if (!color.isValid()) {
        return;
    }

    painter->save();

    // Clipping does not improve performance here

    qreal adjustment = 0.5 * PenWidth::Shadow; // Adjust for the pen

    qreal radius = rect.width() / 2 - adjustment;

    /* The right side is offset by +0.5 for the visible part of the shadow.
     * The other sides are offset by +0.5 or -0.5 because of the pen.
     */
    QRectF shadowRect = rect.adjusted(adjustment, adjustment, adjustment, -adjustment);

    painter->translate(rect.center());
    painter->rotate(45);
    painter->translate(-rect.center());
    painter->setPen(color);
    painter->setBrush(Qt::NoBrush);
    painter->drawRoundedRect(shadowRect, radius, radius);

    painter->restore();
}

void Renderer::renderViewItemPosition(QPainter *painter,
                                      const QStyleOptionViewItem::ViewItemPosition &pos,
                                      const Qt::LayoutDirection direction,
                                      const QRectF &rect,
                                      const QBrush &bg,
                                      const QColor &outline) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    QFlags<Big::Side> sides;
    const bool reverse = direction == Qt::RightToLeft;

    switch (pos) {
    case QStyleOptionViewItem::Invalid:
        painter->setBrush(bg);
        painter->setPen(outline);
        painter->drawRect(rect);
        painter->restore();
        return;
    case QStyleOptionViewItem::Beginning:
        painter->setClipping(true);
        painter->setClipRect(rect);
        sides = SideTop | SideBottom | (reverse ? SideRight : SideLeft);
        break;
    case QStyleOptionViewItem::Middle:;
        sides = SideTop | SideBottom;
        break;
    case QStyleOptionViewItem::End:
        painter->setClipping(true);
        painter->setClipRect(rect);
        sides = SideTop | SideBottom | (reverse ? SideLeft : SideRight);
        break;
    case QStyleOptionViewItem::OnlyOne:
        sides = SideTop | SideBottom | SideLeft | SideRight;
        break;
    }
    renderFocusRect(painter, rect, bg, outline, sides);
    painter->restore();
}

//______________________________________________________________________________
bool Renderer::isX11()
{
    static const bool s_isX11 = KWindowSystem::isPlatformX11();
    return s_isX11;
}

//______________________________________________________________________________
bool Renderer::isWayland()
{
    static const bool s_isWayland = KWindowSystem::isPlatformWayland();
    return s_isWayland;
}

//______________________________________________________________________________
QRectF Renderer::strokedRect(const QRectF &rect, const qreal penWidth) const
{
    /* With a pen stroke width of 1, the rectangle should have each of its
     * sides moved inwards by half a pixel. This allows the stroke to be
     * pixel perfect instead of blurry from sitting between pixels and
     * prevents the rectangle with a stroke from becoming larger than the
     * original size of the rectangle.
     */
    qreal adjustment = 0.5 * penWidth;
    return rect.adjusted(adjustment, adjustment, -adjustment, -adjustment);
}

QMargins Renderer::itemViewItemMargins(const QStyleOptionViewItem *option) const
{
    QMargins margins(Metrics::ItemView_ItemMarginLeft, Metrics::ItemView_ItemMarginTop, Metrics::ItemView_ItemMarginRight, Metrics::ItemView_ItemMarginBottom);
    if (!option) {
        return margins;
    }

    const QFrame *frame = qobject_cast<const QFrame *>(option->widget);
    const QAbstractItemView *abstractItemView = qobject_cast<const QAbstractItemView *>(option->widget);

    const bool isFirst = option->index.row() == 0;
    const bool hasFrame = frame && frame->frameShape() == QFrame::StyledPanel;
    const bool reverse = option->direction == Qt::RightToLeft;

    if (isFirst) {
        margins.setTop(Metrics::ItemView_FirstItemTopMarginHeight);
    }

    // A framed view's border already spaces its items by one pixel.
    if (hasFrame) {
        margins -= {1, isFirst ? 1 : 0, 1, 0};
    }

    // A view that selects cells, not rows, rounds every cell.
    if (abstractItemView && abstractItemView->selectionBehavior() != QAbstractItemView::SelectRows) {
        return margins;
    }

    if ((reverse && option->viewItemPosition == QStyleOptionViewItem::End) || (!reverse && option->viewItemPosition == QStyleOptionViewItem::Beginning)
        || option->viewItemPosition == QStyleOptionViewItem::Middle) {
        margins.setRight(0);
    }
    if ((reverse && option->viewItemPosition == QStyleOptionViewItem::Beginning) || (!reverse && option->viewItemPosition == QStyleOptionViewItem::End)
        || option->viewItemPosition == QStyleOptionViewItem::Middle) {
        margins.setLeft(0);
    }

    return margins;
}

//______________________________________________________________________________
QPainterPath Renderer::roundedPath(const QRectF &rect, Corners corners, qreal radius) const
{
    QPainterPath path;

    // simple cases
    if (corners == 0) {
        path.addRect(rect);
        return path;
    }

    if (corners == AllCorners) {
        path.addRoundedRect(rect, radius, radius);
        return path;
    }

    const QSizeF cornerSize(2 * radius, 2 * radius);

    // rotate counterclockwise
    // top left corner
    if (corners & CornerTopLeft) {
        path.moveTo(rect.topLeft() + QPointF(radius, 0));
        path.arcTo(QRectF(rect.topLeft(), cornerSize), 90, 90);

    } else {
        path.moveTo(rect.topLeft());
    }

    // bottom left corner
    if (corners & CornerBottomLeft) {
        path.lineTo(rect.bottomLeft() - QPointF(0, radius));
        path.arcTo(QRectF(rect.bottomLeft() - QPointF(0, 2 * radius), cornerSize), 180, 90);

    } else {
        path.lineTo(rect.bottomLeft());
    }

    // bottom right corner
    if (corners & CornerBottomRight) {
        path.lineTo(rect.bottomRight() - QPointF(radius, 0));
        path.arcTo(QRectF(rect.bottomRight() - QPointF(2 * radius, 2 * radius), cornerSize), 270, 90);

    } else {
        path.lineTo(rect.bottomRight());
    }

    // top right corner
    if (corners & CornerTopRight) {
        path.lineTo(rect.topRight() + QPointF(0, radius));
        path.arcTo(QRectF(rect.topRight() - QPointF(2 * radius, 0), cornerSize), 0, 90);

    } else {
        path.lineTo(rect.topRight());
    }

    path.closeSubpath();
    return path;
}

//________________________________________________________________________________________________________
bool Renderer::compositingActive() const
{
    if (isX11()) {
#if __has_include(<KX11Extras>)
        return KX11Extras::compositingActive();
#endif
    }

    return true;
}

//____________________________________________________________________
bool Renderer::hasAlphaChannel(const QWidget *widget) const
{
    return compositingActive() && widget && widget->testAttribute(Qt::WA_TranslucentBackground);
}

//______________________________________________________________________________________

QPixmap Renderer::coloredIcon(const QIcon &icon, const QPalette &palette, const QSize &size, qreal devicePixelRatio, QIcon::Mode mode, QIcon::State state)
{
    QIcon renderedIcon = icon;
    if (icon.name().endsWith(QLatin1String("-symbolic"))) {
        const QPalette::ColorGroup colorGroup = mode == QIcon::Disabled ? QPalette::Disabled : palette.currentColorGroup();
        renderedIcon = KDE::icon(icon.name(), KIconColors(palette.color(colorGroup, QPalette::WindowText)));
    }

    const QPalette activePalette = KIconLoader::global()->customPalette();
    const bool changePalette = activePalette != palette;
    if (changePalette) {
        KIconLoader::global()->setCustomPalette(palette);
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPixmap pixmap = renderedIcon.pixmap(size, devicePixelRatio, mode, state);
#else
    Q_UNUSED(devicePixelRatio);
    const QPixmap pixmap = renderedIcon.pixmap(size, mode, state);
#endif
    if (changePalette) {
        if (activePalette == QPalette()) {
            KIconLoader::global()->resetPalette();
        } else {
            KIconLoader::global()->setCustomPalette(activePalette);
        }
    }
    return pixmap;
}

Qt::Edges Renderer::menuSeamlessEdges(const QWidget *widget)
{
    if (widget) {
        auto edges = widget->property(PropertyNames::menuSeamlessEdges).value<Qt::Edges>();
        // Fallback to older property
        if (edges == Qt::Edges() && widget->property(PropertyNames::isTopMenu).toBool()) {
            edges = Qt::TopEdge;
        }
        return edges;
    }
    return Qt::Edges();
}

qreal Renderer::devicePixelRatio(QPainter *painter) const
{
    return painter->device() ? painter->device()->devicePixelRatioF() : qApp->devicePixelRatio();
}
}
