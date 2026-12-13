/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2018, 2020 Vlad Zahorodnii <vlad.zahorodnii@kde.org>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezewindowshadows.h"

#include "breezeboxshadowrenderer.h"
#include "breezemetrics.h"
#include "breezepropertynames.h"
#include "breezerenderer.h"
#include "breezesettings.h"

#include <QDockWidget>
#include <QEvent>
#include <QMenu>
#include <QPixmap>
#include <QPlatformSurfaceEvent>
#include <QToolBar>

namespace Big
{

//_____________________________________________________
QList<ShadowParams> WindowShadows::lookupShadowParams(int shadowSizeEnum)
{
    // libadwaita's popover shadow (_popovers.scss) is the Large size: a one
    // pixel ring, 0 1px 5px 1px at 9 % and 0 2px 14px 3px at 5 %. The other
    // sizes narrow or widen the last.
    int ambient = 14;
    switch (shadowSizeEnum) {
    case InternalSettings::EnumShadowSize::ShadowNone:
        return {};
    case InternalSettings::EnumShadowSize::ShadowSmall:
        ambient = 8;
        break;
    case InternalSettings::EnumShadowSize::ShadowMedium:
        ambient = 11;
        break;
    case InternalSettings::EnumShadowSize::ShadowVeryLarge:
        ambient = 20;
        break;
    default:
        break;
    }
    return {ShadowParams{QPoint(), 0, 0.05, 1}, ShadowParams{QPoint(0, 1), 5, 0.09, 1}, ShadowParams{QPoint(0, 2), ambient, 0.05, 3}};
}

namespace
{
//* The layers in device pixels. The box sits Shadow_Overlap inside the
//* window, so the shadow reaches under its rounded corners; each layer
//* spreads that much more to cast from the window's edge, as CSS does.
QList<ShadowParams> deviceLayers(QList<ShadowParams> layers, qreal dpr)
{
    for (ShadowParams &layer : layers) {
        layer *= dpr;
        layer.spread += Metrics::Shadow_Overlap;
    }
    return layers;
}
}

//_____________________________________________________
WindowShadows::WindowShadows(const std::shared_ptr<Renderer> &renderer)
    : QObject()
    , _renderer(renderer)
{
    Q_ASSERT(renderer);
}

//_______________________________________________________
WindowShadows::~WindowShadows()
{
    qDeleteAll(_shadows);
}

//______________________________________________
void WindowShadows::reset()
{
    _shadowsByRadius.clear();
}

//_______________________________________________________
bool WindowShadows::registerWidget(QWidget *widget, bool force)
{
    // make sure widget is not already registered
    if (_widgets.contains(widget)) {
        return false;
    }

    // check if widget qualifies
    if (!(force || acceptWidget(widget))) {
        return false;
    }

    // try to create shadow directly
    installShadows(widget);
    _widgets.insert(widget);

    // install event filter
    widget->removeEventFilter(this);
    widget->installEventFilter(this);

    // connect destroy signal
    connect(widget, &QObject::destroyed, this, &WindowShadows::widgetDeleted);

    return true;
}

//_______________________________________________________
void WindowShadows::unregisterWidget(QWidget *widget)
{
    if (_widgets.remove(widget)) {
        // uninstall the event filter
        widget->removeEventFilter(this);

        // disconnect all signals
        disconnect(widget, nullptr, this, nullptr);

        // uninstall the shadow
        uninstallShadows(widget);
    }
}

//_______________________________________________________
void WindowShadows::loadConfig()
{
    // reset
    reset();

    // update property for registered widgets
    for (QWidget *widget : _widgets) {
        installShadows(widget);
    }
}

//_______________________________________________________
bool WindowShadows::eventFilter(QObject *object, QEvent *event)
{
    if (Renderer::isX11()) {
        // check event type
        if (event->type() != QEvent::WinIdChange) {
            return false;
        }

        // cast widget
        QWidget *widget(static_cast<QWidget *>(object));

        // install shadows and update winId
        installShadows(widget);

    } else {
        if (event->type() != QEvent::PlatformSurface) {
            return false;
        }

        QWidget *widget(static_cast<QWidget *>(object));
        QPlatformSurfaceEvent *surfaceEvent(static_cast<QPlatformSurfaceEvent *>(event));

        switch (surfaceEvent->surfaceEventType()) {
        case QPlatformSurfaceEvent::SurfaceCreated:
            installShadows(widget);
            break;
        case QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed:
            // Don't care.
            break;
        }
    }

    return false;
}

//_______________________________________________________
TileSet WindowShadows::shadowTiles(QWidget *widget)
{
    bool active = true;

    const QList<ShadowParams> cssLayers = lookupShadowParams(_renderer->decorationConfig()->shadowSize(active));
    if (cssLayers.isEmpty()) {
        return TileSet();
    }

    const qreal radius = shadowRadius(widget);
    Shadow &shadow = _shadowsByRadius[qRound(radius * 100)];
    if (shadow.tiles.isValid()) {
        return shadow.tiles;
    }

    const qreal dpr = devicePixelRatio(widget);
    const QList<ShadowParams> params = deviceLayers(cssLayers, dpr);

    auto withOpacity = [](const QColor &color, qreal opacity) -> QColor {
        QColor c(color);
        c.setAlphaF(opacity);
        return c;
    };

    const QColor color = _renderer->decorationConfig()->shadowColor(active);
    const qreal strength = static_cast<qreal>(_renderer->decorationConfig()->shadowStrength(active)) / 255.0;

    QSize boxSize;
    for (const ShadowParams &layer : std::as_const(params)) {
        boxSize = boxSize.expandedTo(BoxShadowRenderer::calculateMinimumBoxSize(layer.radius));
    }

    const qreal windowRadius = radius * dpr;
    const qreal borderRadius = std::max(qreal(0), windowRadius - Metrics::Shadow_Overlap);

    BoxShadowRenderer shadowRenderer;
    shadowRenderer.setBorderRadius(borderRadius);
    shadowRenderer.setBoxSize(boxSize);

    for (const ShadowParams &layer : std::as_const(params)) {
        shadowRenderer.addShadow(layer.offset, layer.radius, withOpacity(color, layer.opacity * strength), layer.spread);
    }

    QImage shadowTexture = shadowRenderer.render();

    const QRect outerRect(QPoint(0, 0), shadowTexture.size());
    BoxShadowRenderer::cutOutWindow(shadowTexture, outerRect - shadowExtent(params), windowRadius);

    const QPoint innerRectTopLeft = outerRect.center();
    shadow.tiles = TileSet(QPixmap::fromImage(std::move(shadowTexture)), innerRectTopLeft.x(), innerRectTopLeft.y(), 1, 1);
    for (const int tile : {1, 2, 5, 8, 7, 6, 3, 0}) {
        shadow.platformTiles.append(createTile(shadow.tiles.pixmap(tile)));
    }

    return shadow.tiles;
}

//_______________________________________________________
qreal WindowShadows::shadowRadius(QWidget *widget) const
{
    if (isMenu(widget)) {
        return AdwaitaMetrics::isAdwaitaCompactMode() ? AdwaitaMetrics::CompactMenuPopoverRadius : AdwaitaMetrics::popoverRadius();
    }
    if (widget->inherits("QComboBoxPrivateContainer")) {
        return AdwaitaMetrics::popoverRadius();
    }
    return _renderer->frameRadius();
}

//_______________________________________________________
void WindowShadows::widgetDeleted(QObject *object)
{
    QWidget *widget(static_cast<QWidget *>(object));
    _widgets.remove(widget);
}

//_______________________________________________________
void WindowShadows::windowDeleted(QObject *object)
{
    QWindow *window(static_cast<QWindow *>(object));
    _shadows.remove(window);
}

//_______________________________________________________
bool WindowShadows::isMenu(QWidget *widget) const
{
    return qobject_cast<QMenu *>(widget);
}

//_______________________________________________________
bool WindowShadows::isToolTip(QWidget *widget) const
{
    return widget->inherits("QTipLabel") || (widget->windowFlags() & Qt::WindowType_Mask) == Qt::ToolTip;
}

//_______________________________________________________
bool WindowShadows::isDockWidget(QWidget *widget) const
{
    return qobject_cast<QDockWidget *>(widget);
}

//_______________________________________________________
bool WindowShadows::isToolBar(QWidget *widget) const
{
    return qobject_cast<QToolBar *>(widget);
}

//_______________________________________________________
bool WindowShadows::acceptWidget(QWidget *widget) const
{
    // flags
    if (widget->property(PropertyNames::netWMSkipShadow).toBool()) {
        return false;
    }
    if (widget->property(PropertyNames::netWMForceShadow).toBool()) {
        return true;
    }

    // menus
    if (isMenu(widget)) {
        return true;
    }

    // combobox dropdown lists
    if (widget->inherits("QComboBoxPrivateContainer")) {
        return true;
    }

    // tooltips
    if (isToolTip(widget) && !widget->inherits("Plasma::ToolTip")) {
        return true;
    }

    // detached widgets
    if (isDockWidget(widget) || isToolBar(widget)) {
        return true;
    }

    // reject
    return false;
}

//______________________________________________
KWindowShadowTile::Ptr WindowShadows::createTile(const QPixmap &source)
{
    KWindowShadowTile::Ptr tile = KWindowShadowTile::Ptr::create();
    tile->setImage(source.toImage());
    return tile;
}

//_______________________________________________________
void WindowShadows::installShadows(QWidget *widget)
{
    if (!widget) {
        return;
    }

    // only toplevel widgets can cast drop-shadows
    if (!widget->isWindow()) {
        return;
    }

    // widget must have valid native window
    if (!widget->testAttribute(Qt::WA_WState_Created)) {
        return;
    }

    // create shadow tiles if needed
    if (!shadowTiles(widget).isValid()) {
        return;
    }
    const QVector<KWindowShadowTile::Ptr> tiles = _shadowsByRadius.value(qRound(shadowRadius(widget) * 100)).platformTiles;

    // get the underlying window for the widget
    QWindow *window = widget->windowHandle();

    // find a shadow associated with the widget
    KWindowShadow *&shadow = _shadows[window];

    if (!shadow) {
        // if there is no shadow yet, create one
        shadow = new KWindowShadow(window);

        // connect destroy signal
        connect(window, &QWindow::destroyed, this, &WindowShadows::windowDeleted);
    }

    if (shadow->isCreated()) {
        shadow->destroy();
    }

    shadow->setTopTile(tiles[0]);
    shadow->setTopRightTile(tiles[1]);
    shadow->setRightTile(tiles[2]);
    shadow->setBottomRightTile(tiles[3]);
    shadow->setBottomTile(tiles[4]);
    shadow->setBottomLeftTile(tiles[5]);
    shadow->setLeftTile(tiles[6]);
    shadow->setTopLeftTile(tiles[7]);
    shadow->setPadding(shadowMargins(widget));
    shadow->setWindow(window);
    shadow->create();
}

//_______________________________________________________
QMargins WindowShadows::shadowExtent(const QList<ShadowParams> &params)
{
    QSize boxSize;
    for (const ShadowParams &layer : params) {
        boxSize = boxSize.expandedTo(BoxShadowRenderer::calculateMinimumBoxSize(layer.radius));
    }
    QSize shadowSize;
    for (const ShadowParams &layer : params) {
        shadowSize = shadowSize.expandedTo(BoxShadowRenderer::calculateMinimumShadowTextureSize(boxSize, layer.radius, layer.offset, layer.spread));
    }

    const QRect shadowRect(QPoint(0, 0), shadowSize);

    QRect boxRect(QPoint(0, 0), boxSize);
    boxRect.moveCenter(shadowRect.center());

    return QMargins(boxRect.left() - shadowRect.left() - Metrics::Shadow_Overlap,
                    boxRect.top() - shadowRect.top() - Metrics::Shadow_Overlap,
                    shadowRect.right() - boxRect.right() - Metrics::Shadow_Overlap,
                    shadowRect.bottom() - boxRect.bottom() - Metrics::Shadow_Overlap);
}

//_______________________________________________________
QMargins WindowShadows::shadowMargins(QWidget *widget) const
{
    const QList<ShadowParams> cssLayers = lookupShadowParams(_renderer->decorationConfig()->shadowSize(true));
    if (cssLayers.isEmpty()) {
        return QMargins();
    }
    QMargins margins = shadowExtent(deviceLayers(cssLayers, devicePixelRatio(widget)));

    if (widget->inherits("QBalloonTip")) {
        // Balloon tip needs special margins to deal with the arrow.
        int top = widget->contentsMargins().top();
        int bottom = widget->contentsMargins().bottom();

        // Need to decrement default size further due to extra hard coded round corner.
        margins -= 1;

        // Arrow can be either to the top or the bottom. Adjust margins accordingly.
        const int diff = qAbs(top - bottom);
        if (top > bottom) {
            margins.setTop(margins.top() - diff);
        } else {
            margins.setBottom(margins.bottom() - diff);
        }
    }

    return margins;
}

//_______________________________________________________
void WindowShadows::uninstallShadows(QWidget *widget)
{
    delete _shadows.take(widget->windowHandle());
}

//_______________________________________________________
qreal WindowShadows::devicePixelRatio(QWidget *widget)
{
    // On Wayland, the compositor will upscale the shadow tiles if necessary.
    return Renderer::isWayland() ? 1 : widget->devicePixelRatioF();
}
}
