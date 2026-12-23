/**************************************************************************/
/* gear_drag.hpp                                                          */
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
 * @file gear_drag.hpp
 * @brief Declares what the views drag to each other: gear from the list and slots of the chain.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>

#include "gear_catalogue.hpp"
#include "ui/canvas.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Holds what is being dragged: one of the two is set.
    struct GearDrag
    {
            std::optional<std::size_t> gear; ///< Holds a catalogue index, for new gear.
            std::optional<SlotId> slot;      ///< Holds a slot, for gear already in the chain.
    };

    /// @brief Lets the last item be dragged as new gear, with its picture under the pointer.
    /// @param gear The catalogue index.
    void offer_gear(const Canvas& canvas, std::size_t gear);

    /// @brief Lets the last item be dragged as a slot of the chain.
    /// @param slot The slot.
    /// @param gear Its catalogue index, for the picture.
    void offer_slot(const Canvas& canvas, SlotId slot, std::size_t gear);

    /// @brief Reads what is being dragged anywhere in the window, or nullopt.
    std::optional<GearDrag> current_drag();

    /// @brief Takes a drag that is dropped on a rectangle this frame.
    /// @param id The ImGui id of the rectangle.
    /// @param wanted False leaves the drag to another target and shows it is refused here.
    std::optional<GearDrag> take_drop(const Canvas& canvas, const char* id, const Rect& rect,
                                      bool wanted);
} // namespace ui
