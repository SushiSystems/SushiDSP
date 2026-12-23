/**************************************************************************/
/* room_edits.hpp                                                         */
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
 * @file room_edits.hpp
 * @brief Declares the interface that reads and edits the rooms of the rig on show.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>

#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_host.hpp>

#include "ui/geometry.hpp"

/// @brief Reads and edits the rooms of the rig on show, named by their numbers. A refused edit
/// leaves the rooms as they were. GUI thread only.
class RoomEdits
{
    public:
        virtual ~RoomEdits() = default;

        /// @brief Counts the rooms.
        virtual std::size_t room_count() const = 0;

        /// @brief Names the slot a room runs in.
        /// @pre room is below room_count().
        virtual ui::SlotId room_slot(std::size_t room) const = 0;

        /// @brief Reads a room: its shell, its poses and its microphones.
        /// @pre room is below room_count().
        virtual SushiDSP::Room::Arrangement room(std::size_t room) const = 0;

        /// @brief Returns the node that renders a room, or nullptr while nothing of the room is
        /// heard.
        /// @pre room is below room_count().
        virtual const SushiDSP::room::RoomHost* room_node(std::size_t room) const = 0;

        /// @brief Replaces a room's arrangement: its shell, its poses and its microphones' gear.
        /// @pre room is below room_count().
        virtual void arrange_room(std::size_t room,
                                  const SushiDSP::Room::Arrangement& arrangement) = 0;

        /// @brief Puts a cabinet in an open room, or in a new one when `room` is the room count.
        /// @return False when the edit was refused.
        virtual bool move_cabinet(std::size_t lane, std::size_t room) = 0;

        /// @brief Adds a microphone to a room.
        /// @return The microphone's slot, or nullopt when the edit was refused.
        virtual std::optional<ui::SlotId> add_microphone(std::size_t room) = 0;
};
