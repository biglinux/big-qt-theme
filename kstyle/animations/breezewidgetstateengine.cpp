/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "breezewidgetstateengine.h"

namespace Big
{

//____________________________________________________________
bool WidgetStateEngine::registerWidget(QObject *target, AnimationModes modes)
{
    if (!target) {
        return false;
    }
    // Animations are made on the first change of state (updateState()):
    // most widgets never change.
    if (modes) {
        _lazy[target].registered |= quint8(modes);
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
    _lazy[target].registered |= VisualFocus;
    connect(target, &QObject::destroyed, this, &WidgetStateEngine::unregisterWidget, Qt::UniqueConnection);
    return true;
}

//____________________________________________________________
bool WidgetStateEngine::updateState(const QObject *object, AnimationMode mode, bool value)
{
    DataMap<WidgetStateData>::Value data(WidgetStateEngine::data(object, mode));
    if (!data) {
        const auto previous = changedFrom(object, quint8(mode), value);
        if (!previous) {
            return false;
        }
        data = new WidgetStateData(this, const_cast<QObject *>(object), duration(), *previous);
        dataMap(mode).insert(object, data, enabled());
    }
    return data.data()->updateState(value);
}

//____________________________________________________________
bool WidgetStateEngine::updateVisualFocus(const QObject *object, bool value)
{
    auto data = _visualFocusData.find(object).data();
    if (!data) {
        const auto previous = changedFrom(object, VisualFocus, value);
        if (!previous) {
            return false;
        }
        data = new WidgetStateData(this, const_cast<QObject *>(object), duration(), *previous);
        _visualFocusData.insert(object, data, enabled());
    }
    return data->updateState(value);
}

//____________________________________________________________
std::optional<bool> WidgetStateEngine::changedFrom(const QObject *object, quint8 bit, bool value)
{
    const auto lazy = _lazy.find(object);
    if (lazy == _lazy.end() || !(lazy->registered & bit) || !enabled()) {
        return std::nullopt;
    }
    // The first state seen is drawn at once, as WidgetStateData records it:
    // a widget shown checked or focused does not fade in.
    const bool seen = lazy->seen & bit;
    const bool previous = lazy->on & bit;
    lazy->seen |= bit;
    lazy->on = value ? lazy->on | bit : lazy->on & ~bit;
    if (!seen || previous == value) {
        return std::nullopt;
    }
    return previous;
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
    case AnimationPressed:
        return _pressedData;
    }
}
}
