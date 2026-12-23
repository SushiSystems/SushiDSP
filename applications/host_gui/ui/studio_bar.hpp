/**************************************************************************/
/* studio_bar.hpp                                                         */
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
 * @file studio_bar.hpp
 * @brief Declares the bar under the studio.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "chain_edits.hpp"
#include "room_edits.hpp"
#include "slot_settings.hpp"
#include "ui/canvas.hpp"
#include "ui/page.hpp"
#include "ui/studio_selection.hpp"
#include "ui/studio_stage.hpp"

namespace ui
{
    /// @brief Holds the parts of the rig the bar shows and changes.
    struct StudioBarParts
    {
            ChainEdits& chain;   ///< Holds the chain with the selected cabinet.
            RoomEdits& rooms;    ///< Holds the rooms it can stand in.
            SlotSettings& slots; ///< Holds its settings.
    };

    /// @brief Draws the bar: the selected cabinet, the room it stands in and the mixer's button.
    /// @param size The studio's size, the bar included.
    /// @param page The page on show; the mixer's button turns it.
    void draw_studio_bar(const Canvas& canvas, Vec2 size, const StudioStage& stage,
                         StudioSelection& selection, const StudioBarParts& around, Page& page);
} // namespace ui
