/**************************************************************************/
/* studio_painter.hpp                                                     */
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
 * @file studio_painter.hpp
 * @brief Declares the drawing of the rooms and what stands in them.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "ui/canvas.hpp"
#include "ui/room_model.hpp"
#include "ui/studio_hand.hpp"
#include "ui/studio_selection.hpp"
#include "ui/studio_stage.hpp"

namespace ui
{
    /// @brief Holds what is marked in the rooms.
    struct StudioMarks
    {
            const StudioSelection& selection;               ///< Holds what is selected.
            const std::optional<StudioHand::Grip>& hovered; ///< Holds what the pointer is over.
            std::optional<std::size_t> landing; ///< Holds the room a held cabinet would land in.
    };

    /// @brief Draws the rooms on show, what stands in them, and their names and numbers.
    /// @param rect The view the stage's camera is framed to.
    /// @param looks How the cabinets of each room are dressed, by the room's number.
    void draw_studio(const Canvas& canvas, const Rect& rect, const StudioStage& stage,
                     const StudioMarks& marks,
                     const std::vector<std::vector<CabinetLook>>& looks);
} // namespace ui
