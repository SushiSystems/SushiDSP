/**************************************************************************/
/* gear_controls.hpp                                                      */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiDSP                                */
/*                https://github.com/SushiSystems/SushiDSP                */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file gear_controls.hpp
 * @brief Declares the working controls of a piece of gear and the bar that names it.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include "chain_edits.hpp"
#include "slot_settings.hpp"
#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/panel_library.hpp"

namespace ui
{
    struct GearFront;

    /// @brief Returns the canvas a piece of gear is drawn on when it is fitted into a rectangle,
    /// in the gear's own units.
    /// @param size The gear's size in those units.
    Canvas gear_canvas(const Canvas& canvas, const Rect& box, Vec2 size);

    /// @brief Draws one side of a slot's gear with controls that write the slot: its knobs,
    /// switches and faders, and on the front the switch that turns it off.
    /// @param own The canvas gear_canvas() returned.
    /// @param side The side shown; gear without a rear shows its front.
    void draw_working_gear(const Canvas& own, const GearFront& front, SlotSettings& slots,
                           ChainEdits& chain, SlotId slot, GearSide side = GearSide::Front);

    /// @brief Draws the bar that names a slot's gear, turns it off and steps to the gear listed
    /// before or after it.
    /// @param label The word left of the bar, or "".
    void gear_bar(const Canvas& canvas, const Rect& rect, const std::string& label,
                  SlotSettings& slots, ChainEdits& chain, SlotId slot);
} // namespace ui
