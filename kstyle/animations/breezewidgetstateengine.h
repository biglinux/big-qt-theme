/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "breezebaseengine.h"
#include "breezedatamap.h"
#include "breezestyletypes.h"
#include "breezewidgetstatedata.h"

#include <QHash>

#include <optional>

namespace Big
{

//* used for simple widgets
class WidgetStateEngine : public BaseEngine
{
    Q_OBJECT

public:
    //* constructor
    explicit WidgetStateEngine(QObject *parent)
        : BaseEngine(parent)
    {
    }

    //* register widget
    bool registerWidget(QObject *target, AnimationModes modes);

    //* register keyboard-visible focus animation
    bool registerVisualFocus(QObject *target);

    //* true if widget hover state is changed
    bool updateState(const QObject *, AnimationMode, bool);

    //* update keyboard-visible focus state
    bool updateVisualFocus(const QObject *, bool);

    //* true if widget is animated
    // void* because object is just used as key for lookup
    bool isAnimated(const void *, AnimationMode);

    //* animation opacity,
    // void* because object is just used as key for lookup
    qreal opacity(const void *object, AnimationMode mode)
    {
        return isAnimated(object, mode) ? data(object, mode).data()->opacity() : AnimationData::OpacityInvalid;
    }

    //* keyboard-visible focus opacity
    qreal visualFocusOpacity(const void *object)
    {
        const auto value = _visualFocusData.find(object).data();
        return value ? value->opacity() : AnimationData::OpacityInvalid;
    }

    //* animation mode
    /** precedence on focus */
    AnimationMode frameAnimationMode(const QObject *object)
    {
        if (isAnimated(object, AnimationFocus)) {
            return AnimationFocus;
        } else if (isAnimated(object, AnimationHover)) {
            return AnimationHover;
        } else {
            return AnimationNone;
        }
    }

    //* animation opacity
    /** precedence on focus */
    qreal frameOpacity(const QObject *object)
    {
        if (isAnimated(object, AnimationFocus)) {
            return data(object, AnimationFocus).data()->opacity();
        } else if (isAnimated(object, AnimationHover)) {
            return data(object, AnimationHover).data()->opacity();
        } else {
            return AnimationData::OpacityInvalid;
        }
    }

    //* animation mode
    /** precedence on mouseOver */
    AnimationMode buttonAnimationMode(const QObject *object)
    {
        if (isAnimated(object, AnimationHover)) {
            return AnimationHover;
        } else if (isAnimated(object, AnimationFocus)) {
            return AnimationFocus;
        } else {
            return AnimationNone;
        }
    }

    //* animation opacity
    /** precedence on mouseOver */
    qreal buttonOpacity(const QObject *object)
    {
        if (isAnimated(object, AnimationHover)) {
            return data(object, AnimationHover).data()->opacity();
        } else if (isAnimated(object, AnimationFocus)) {
            return data(object, AnimationFocus).data()->opacity();
        } else {
            return AnimationData::OpacityInvalid;
        }
    }

    //* duration
    void setEnabled(bool value) override
    {
        BaseEngine::setEnabled(value);
        _hoverData.setEnabled(value);
        _focusData.setEnabled(value);
        _pressedData.setEnabled(value);
        _visualFocusData.setEnabled(value);
    }

    //* duration
    void setDuration(int value) override
    {
        BaseEngine::setDuration(value);
        _hoverData.setDuration(value);
        _focusData.setDuration(value);
        _pressedData.setDuration(value / 2);
        _visualFocusData.setDuration(value);
    }

public Q_SLOTS:

    //* remove widget from map
    bool unregisterWidget(QObject *object) override
    {
        if (!object) {
            return false;
        }
        bool found = false;
        if (_hoverData.unregisterWidget(object)) {
            found = true;
        }
        if (_focusData.unregisterWidget(object)) {
            found = true;
        }
        if (_pressedData.unregisterWidget(object)) {
            found = true;
        }
        if (_visualFocusData.unregisterWidget(object)) {
            found = true;
        }
        _lazy.remove(object);
        return found;
    }

protected:
    //* returns data associated to widget
    // void* because object is just used as key for lookup
    DataMap<WidgetStateData>::Value data(const void *, AnimationMode);

    //* returns data map associated to animation mode
    DataMap<WidgetStateData> &dataMap(AnimationMode);

    //* records a state of a widget without data; returns the state a change
    //* starts from when it needs data
    std::optional<bool> changedFrom(const QObject *, quint8 bit, bool value);

private:
    //* maps
    DataMap<WidgetStateData> _hoverData;
    DataMap<WidgetStateData> _focusData;
    DataMap<WidgetStateData> _pressedData;
    DataMap<WidgetStateData> _visualFocusData;

    //* a registered widget's states until they change, one bit per
    //* AnimationMode and VisualFocus
    struct Lazy {
        quint8 registered = 0;
        quint8 seen = 0;
        quint8 on = 0;
    };
    static constexpr quint8 VisualFocus = 0x10;
    QHash<const QObject *, Lazy> _lazy;
};
}
