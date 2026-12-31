/**************************************************************************/
/* room_list.hpp                                                          */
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
 * @file room_list.hpp
 * @brief Declares the list of the rooms a cabinet can stand in.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/nodes/room/room_preset.hpp>

#include "room_shelf.hpp"
#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/selector_tile.hpp"

namespace ui
{
    /// @brief Names the room on show, when it is one of the list.
    struct RoomMark
    {
            std::optional<SushiDSP::room::RoomKind> shipped; ///< Holds the shipped room.
            std::string saved; ///< Holds the file of the saved room, or "".
    };

    /// @brief Holds what was chosen in the list this frame; at most one is set.
    struct RoomChoice
    {
            std::optional<SushiDSP::room::RoomKind> shipped; ///< Holds a shipped room to move into.
            std::optional<std::string> saved;   ///< Holds the file of a saved room to move into.
            std::optional<std::string> removed; ///< Holds the file of a saved room to delete.
    };

    /// @brief Lists the shipped rooms and the saved ones under them, each as a small picture. The
    /// cross of a saved room deletes it when it is clicked twice.
    class RoomList
    {
        public:
            /// @brief Draws the list into a rectangle, scrolled when it is longer.
            RoomChoice draw(const Canvas& canvas, const Rect& rect, const RoomMark& mark,
                            const std::vector<SavedRoom>& saved);

        private:
            /// @brief Draws a saved room at a place of the grid, and its cross.
            void draw_saved(const Canvas& list, const TileGrid& grid, std::size_t place,
                            const RoomMark& mark, const SavedRoom& room, RoomChoice& choice);

            /// @brief Holds the file of the room whose cross was clicked once.
            std::string asked_;
    };
} // namespace ui
