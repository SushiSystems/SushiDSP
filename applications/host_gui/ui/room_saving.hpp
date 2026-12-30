/**************************************************************************/
/* room_saving.hpp                                                        */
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
 * @file room_saving.hpp
 * @brief Declares the field a room is saved under a name in.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <string>

#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "room_shelf.hpp"

namespace ui
{
    /// @brief Asks for a name and puts the room on the shelf under it. A name that is taken turns
    /// the button to "Replace".
    class RoomSaving
    {
        public:
            /// @brief Opens the field.
            /// @param name The name it starts with.
            /// @pre Called in the same window as draw().
            void open(const std::string& name);

            /// @brief Draws the field while it is open and saves the room when it is asked to. A
            /// refusal keeps it open and is shown in it.
            void draw(const SushiDSP::Room::Arrangement& room, RoomShelf& shelf);

        private:
            std::array<char, 80> name_{};
            std::string refusal_;
    };
} // namespace ui
