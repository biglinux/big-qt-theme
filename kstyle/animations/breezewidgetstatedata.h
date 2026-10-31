/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "breezegenericdata.h"

#include <optional>

namespace Big
{

//* handle widget state (hover/focus/enable) changes
class WidgetStateData : public GenericData
{
    Q_OBJECT

public:
    //* constructor; without a state, the first update only records one
    WidgetStateData(QObject *parent, QObject *target, int duration, std::optional<bool> state = std::nullopt)
        : GenericData(parent, target, duration)
        , _initialized(state.has_value())
        , _state(state.value_or(false))
    {
    }

    //* destructor
    virtual ~WidgetStateData()
    {
    }

    /**
    returns true if hover has Changed
    and starts timer accordingly
    */
    virtual bool updateState(bool value);

private:
    bool _initialized;
    bool _state;
};
}
