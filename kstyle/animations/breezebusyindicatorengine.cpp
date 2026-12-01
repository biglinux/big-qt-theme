/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezebusyindicatorengine.h"

#include "breezemetrics.h"
#include "breezequickitems.h"

#include <QVariant>
#include <QWidget>
#include <QWindow>

namespace Big
{

//_______________________________________________
BusyIndicatorEngine::BusyIndicatorEngine(QObject *object)
    : BaseEngine(object)
{
}

//_______________________________________________
bool BusyIndicatorEngine::registerWidget(QObject *object)
{
    // check widget validity
    if (!object) {
        return false;
    }

    // create new data class
    if (!_data.contains(object)) {
        _data.insert(object, new BusyIndicatorData(this));

        // connect destruction signal
        connect(object, &QObject::destroyed, this, &BusyIndicatorEngine::unregisterWidget, Qt::UniqueConnection);

        if (isQuickItem(object)) {
            connect(object, SIGNAL(visibleChanged()), this, SLOT(stopHiddenQuickItem()));
        }
    }

    return true;
}

//____________________________________________________________
bool BusyIndicatorEngine::isAnimated(const QObject *object)
{
    DataMap<BusyIndicatorData>::Value data(BusyIndicatorEngine::data(object));
    return data && data.data()->isAnimated();
}

//____________________________________________________________
void BusyIndicatorEngine::setDuration(int value)
{
    if (duration() == value) {
        return;
    }
    BaseEngine::setDuration(value);

    // restart timer with specified time
    if (_animation) {
        _animation.data()->setDuration(value);
    }
}

//____________________________________________________________
void BusyIndicatorEngine::setEnabled(bool value)
{
    if (enabled() == value) {
        return;
    }
    BaseEngine::setEnabled(value);
    stopAnimation();

    // Each bar repaints: a disabled engine leaves it still, an enabled one
    // starts it again from that paint.
    for (DataMap<BusyIndicatorData>::iterator iter = _data.begin(); iter != _data.end(); ++iter) {
        iter.value().data()->setAnimated(false);
        QObject *object = const_cast<QObject *>(static_cast<const QObject *>(iter.key()));
        if (isQuickItem(object)) {
            if (auto quick = quickItemFunctions()) {
                quick->polish(object);
            }
            continue;
        }
        if (auto widget = qobject_cast<QWidget *>(object)) {
            widget->update();
        }
    }
}

//____________________________________________________________
void BusyIndicatorEngine::setAnimated(const QObject *object, bool value)
{
    DataMap<BusyIndicatorData>::Value data(BusyIndicatorEngine::data(object));
    if (data) {
        // update data
        data.data()->setAnimated(value);

        // start timer if needed
        if (value) {
            if (!_animation) {
                // create animation if not already there
                _animation = new Animation(duration(), this);

                // setup
                _animation.data()->setStartValue(0);
                _animation.data()->setEndValue(2 * Metrics::ProgressBar_BusyIndicatorSize);
                _animation.data()->setTargetObject(this);
                _animation.data()->setPropertyName("value");
                _animation.data()->setLoopCount(-1);
                _animation.data()->setDuration(duration());
            }

            // start if  not already running
            if (!_animation.data()->isRunning()) {
                _animation.data()->start();
            }
        }
    }
}

//____________________________________________________________
DataMap<BusyIndicatorData>::Value BusyIndicatorEngine::data(const QObject *object)
{
    return _data.find(object).data();
}

//_______________________________________________
void BusyIndicatorEngine::setValue(int value)
{
    if (value == _value) {
        return;
    }
    _value = value;

    bool animated(false);

    // loop over objects in map
    for (DataMap<BusyIndicatorData>::iterator iter = _data.begin(); iter != _data.end(); ++iter) {
        if (iter.value().data()->isAnimated()) {
            const void *key = iter.key();
            QObject *obj = const_cast<QObject *>(static_cast<const QObject *>(key));
            if (isQuickItem(obj)) {
                // As for a widget, only a paint turns the flag on again. An item
                // nobody draws, in a minimized window or a hidden QQuickWidget,
                // gets none and stops; without the helper nothing repaints it.
                iter.value().data()->setAnimated(false);
                QuickItemFunctions *quick = quickItemFunctions();
                if (!quick) {
                    continue;
                }
                quick->polish(obj);
                animated = true;
            } else if (QWidget *widget = qobject_cast<QWidget *>(obj)) {
                // Only a paint turns the flag on again; a hidden bar gets none
                // and would otherwise keep the animation running for good.
                if (!widget->isVisible()) {
                    iter.value().data()->setAnimated(false);
                    continue;
                }
                widget->update();
                // In a window nobody sees, such as a minimized one, the update
                // waits for the window's next exposure, whose paint starts the
                // bar again.
                const QWindow *window = widget->window()->windowHandle();
                if (window && !window->isExposed()) {
                    iter.value().data()->setAnimated(false);
                    continue;
                }
                animated = true;
            }
        }
    }

    if (!animated) {
        stopAnimation();
    }
}

//__________________________________________________________
void BusyIndicatorEngine::stopHiddenQuickItem()
{
    // Its animation restarts from the paint that shows it again.
    QObject *item = sender();
    if (item && !item->property("visible").toBool()) {
        setAnimated(item, false);
    }
}

//__________________________________________________________
void BusyIndicatorEngine::stopAnimation()
{
    if (_animation) {
        _animation.data()->stop();
        _animation.data()->deleteLater();
        _animation.clear();
    }
}

//__________________________________________________________
bool BusyIndicatorEngine::unregisterWidget(QObject *object)
{
    const bool removed(_data.unregisterWidget(object));
    if (_data.isEmpty()) {
        stopAnimation();
    }

    return removed;
}
}
