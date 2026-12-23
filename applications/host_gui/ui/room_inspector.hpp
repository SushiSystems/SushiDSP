/**************************************************************************/
/* room_inspector.hpp                                                     */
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
 * @file room_inspector.hpp
 * @brief Declares the pane that edits a room and what stands in it by number.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "cabinet_responses.hpp"
#include "room_edits.hpp"
#include "slot_settings.hpp"
#include "ui/response_field.hpp"
#include "ui/scene_interaction.hpp"

namespace ui
{
    /// @brief Edits one room of the rig: the selected cabinet, microphone, listener or furnishing,
    /// and the room itself down to every surface.
    class RoomInspector
    {
        public:
            /// @brief Holds what the pane shows and changes outside itself.
            struct Surroundings
            {
                    RoomEdits& rooms;            ///< Holds the rooms.
                    SlotSettings& slots;         ///< Holds the settings of rooms and microphones.
                    CabinetResponses& responses; ///< Holds the cabinets' impulse responses.
            };

            /// @brief Draws the pane at the cursor of the current window.
            /// @param room The room, below the count of the rooms.
            /// @param selected The selected item; cleared when it leaves the room.
            /// @param response_directory The folder the impulse responses are looked for in.
            void draw(const Surroundings& around, std::size_t room,
                      std::optional<SceneItem>& selected, const std::string& response_directory);

        private:
            using Arrangement = SushiDSP::Room::Arrangement;

            /// @brief Draws the fields of the selected item.
            /// @return True when the arrangement changed.
            bool draw_item(const Surroundings& around, Arrangement& arrangement,
                           std::optional<SceneItem>& selected,
                           const std::string& response_directory);

            /// @brief Draws the fields of a microphone.
            bool draw_microphone(SlotSettings& slots, Arrangement& arrangement,
                                 const SceneItem& selected);

            /// @brief Draws the room's size, faces, openings and furnishings.
            bool draw_room(Arrangement& arrangement);

            ResponseField response_;
            int added_surface_ = 0;
            int added_material_ = 0;
            int added_item_ = 0;
    };
} // namespace ui
