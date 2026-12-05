/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 * SPDX-FileCopyrightText: 2020 Vlad Zahorodnii <vlad.zahorodnii@kde.org>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "breezerenderer.h"
#include "breezetileset.h"

#include <KWindowShadow>

#include <QHash>
#include <QMap>
#include <QMargins>
#include <QObject>
#include <QSet>

namespace Big
{

struct ShadowParams {
    ShadowParams() = default;

    ShadowParams(const QPoint &offset, int radius, qreal opacity)
        : offset(offset)
        , radius(radius)
        , opacity(opacity)
    {
    }

    QPoint offset;
    int radius = 0;
    qreal opacity = 0;

    void operator*=(qreal factor)
    {
        offset *= factor;
        radius = qRound(radius * factor);
    }
};

struct CompositeShadowParams {
    CompositeShadowParams() = default;

    CompositeShadowParams(const QPoint &offset, const ShadowParams &shadow1, const ShadowParams &shadow2)
        : offset(offset)
        , shadow1(shadow1)
        , shadow2(shadow2)
    {
    }

    bool isNone() const
    {
        return qMax(shadow1.radius, shadow2.radius) == 0;
    }

    QPoint offset;
    ShadowParams shadow1;
    ShadowParams shadow2;

    void operator*=(qreal factor)
    {
        offset *= factor;
        shadow1 *= factor;
        shadow2 *= factor;
    }
};

//* The shadows menus, tooltips and floating docks ask the compositor for.
class WindowShadows : public QObject
{
    Q_OBJECT

public:
    //* constructor
    explicit WindowShadows(const std::shared_ptr<Renderer> &renderer);

    //* destructor
    ~WindowShadows() override;

    //* shadow params from size enum
    static CompositeShadowParams lookupShadowParams(int shadowSizeEnum);

    //* reset
    void reset();

    //* load config
    void loadConfig();

    //* register widget
    bool registerWidget(QWidget *, bool force = false);

    //* unregister widget
    void unregisterWidget(QWidget *);

    //* event filter
    bool eventFilter(QObject *, QEvent *) override;

    //* shadow tiles
    /** is public because it is also needed for mdi windows */
    TileSet shadowTiles(QWidget *);

    //* return device pixel ratio for the window containing the widget
    static qreal devicePixelRatio(QWidget *);

    //* how far past the window a shadow of these params reaches, in their pixels
    static QMargins shadowExtent(const CompositeShadowParams &);

    //* the shadow margins for the given widget, in the pixels of its shadow tiles
    QMargins shadowMargins(QWidget *) const;

protected Q_SLOTS:

    //* unregister widget
    void widgetDeleted(QObject *);

    //* unregister window
    void windowDeleted(QObject *);

protected:
    //* true if widget is a menu
    bool isMenu(QWidget *) const;

    //* true if widget is a tooltip
    bool isToolTip(QWidget *) const;

    //* dock widget
    bool isDockWidget(QWidget *) const;

    //* toolbar
    bool isToolBar(QWidget *) const;

    //* accept widget
    bool acceptWidget(QWidget *) const;

    //* the corner radius the widget is drawn with, which its shadow follows
    qreal shadowRadius(QWidget *) const;

    // create shadow tile from pixmap
    KWindowShadowTile::Ptr createTile(const QPixmap &);

    //* installs shadow on given widget in a platform independent way
    void installShadows(QWidget *);

    //* uninstalls shadow on given widget in a platform independent way
    void uninstallShadows(QWidget *);

private:
    //* renderer
    std::shared_ptr<Renderer> _renderer;

    //* registered widgets
    QSet<QWidget *> _widgets;

    //* managed shadows
    QMap<QWindow *, KWindowShadow *> _shadows;

    //* a shadow for one corner radius, and its tiles as the compositor takes them
    struct Shadow {
        TileSet tiles;
        QVector<KWindowShadowTile::Ptr> platformTiles;
    };

    //* shadows by corner radius, in hundredths of a pixel: a menu is rounder
    //* than a tooltip, and a shadow cut for another radius shows in its corners
    QHash<int, Shadow> _shadowsByRadius;
};
}
