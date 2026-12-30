/**************************************************************************/
/* gear_view.hpp                                                          */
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
 * @file gear_view.hpp
 * @brief Declares the large view of the selected amplifier, rack unit or row of pedals.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "chain_edits.hpp"
#include "slot_settings.hpp"
#include "ui/canvas.hpp"
#include "ui/gear_fronts.hpp"
#include "ui/panel_library.hpp"

namespace ui
{
    /// @brief Holds the height of the bar under the view that names the gear, in design units.
    inline constexpr float K_GEAR_BAR_HEIGHT = 52.0f;

    /// @brief Draws the selected gear large enough to work: an amplifier or a rack unit alone, a
    /// pedal beside the other pedals of its stage.
    /// @param size The view's size, the bar included.
    /// @param side The side an amplifier shows; the button beside one with a rear turns it.
    /// @pre The selected slot, when there is one, holds no cabinet; the studio shows those.
    void draw_gear_view(const Canvas& canvas, Vec2 size, SlotSettings& slots, ChainEdits& chain,
                        const FrontOf& front_of, GearSide& side);
} // namespace ui
