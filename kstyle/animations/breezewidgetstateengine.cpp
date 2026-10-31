/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezewidgetstateengine.h"

#include "breezeenabledata.h"

namespace Big
{

//____________________________________________________________
bool WidgetStateEngine::registerWidget(QObject *target, AnimationModes modes)
{
    if (!target) {
        return false;
    }
    // Hover, focus and press animations are made on the widget's first change
    // of state (updateState()): most widgets never change. Enabling is watched
    // by its data, so that one is made now.
    const AnimationModes lazy = modes & (AnimationHover | AnimationFocus | AnimationPressed);
    if (lazy) {
        _lazyModes[target] |= lazy;
    }
    if (modes & AnimationEnable && !_enableData.contains(target)) {
        _enableData.insert(target, new EnableData(this, target, duration()), enabled());
    }

    // connect destruction signal
    connect(target, &QObject::destroyed, this, &WidgetStateEngine::unregisterWidget, Qt::UniqueConnection);

    return true;
}

//____________________________________________________________
bool WidgetStateEngine::registerVisualFocus(QObject *target)
{
    if (!target) {
        return false;
    }
    _lazyVisualFocus.insert(target);
    connect(target, &QObject::destroyed, this, &WidgetStateEngine::unregisterWidget, Qt::UniqueConnection);
    return true;
}

//____________________________________________________________
bool WidgetStateEngine::updateState(const QObject *object, AnimationMode mode, bool value)
{
    DataMap<WidgetStateData>::Value data(WidgetStateEngine::data(object, mode));
    if (!data) {
        // Nothing to animate until the state first turns on.
        const auto lazy = _lazyModes.constFind(object);
        if (!value || lazy == _lazyModes.cend() || !(*lazy & mode) || !enabled()) {
            return false;
        }
        data = new WidgetStateData(this, const_cast<QObject *>(object), duration());
        dataMap(mode).insert(object, data, enabled());
    }
    return data.data()->updateState(value);
}

//____________________________________________________________
bool WidgetStateEngine::updateVisualFocus(const QObject *object, bool value)
{
    auto data = _visualFocusData.find(object).data();
    if (!data) {
        if (!value || !_lazyVisualFocus.contains(object) || !enabled()) {
            return false;
        }
        data = new WidgetStateData(this, const_cast<QObject *>(object), duration());
        _visualFocusData.insert(object, data, enabled());
    }
    return data->updateState(value);
}

//____________________________________________________________
bool WidgetStateEngine::isAnimated(const void *object, AnimationMode mode)
{
    DataMap<WidgetStateData>::Value data(WidgetStateEngine::data(object, mode));
    return (data && data.data()->animation() && data.data()->animation().data()->isRunning());
}

//____________________________________________________________
DataMap<WidgetStateData>::Value WidgetStateEngine::data(const void *object, AnimationMode mode)
{
    switch (mode) {
    case AnimationHover:
        return _hoverData.find(object).data();
    case AnimationFocus:
        return _focusData.find(object).data();
    case AnimationEnable:
        return _enableData.find(object).data();
    case AnimationPressed:
        return _pressedData.find(object).data();
    default:
        return DataMap<WidgetStateData>::Value();
    }
}

//____________________________________________________________
DataMap<WidgetStateData> &WidgetStateEngine::dataMap(AnimationMode mode)
{
    switch (mode) {
    default:
    case AnimationHover:
        return _hoverData;
    case AnimationFocus:
        return _focusData;
    case AnimationEnable:
        return _enableData;
    case AnimationPressed:
        return _pressedData;
    }
}
}
