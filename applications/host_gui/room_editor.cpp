/**************************************************************************/
/* room_editor.cpp                                                        */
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
 * @file room_editor.cpp
 * @brief Implements the edits of the rooms of the rig that is open.
 * @author Mustafa Garip & Sushi Systems
 */

#include "room_editor.hpp"

#include <stdexcept>
#include <string>

RoomEditor::RoomEditor(OpenRig& rig) : open_(rig)
{
}

std::size_t RoomEditor::room_count() const
{
    return open_.hidden().rooms.size();
}

RoomEditor::SlotId RoomEditor::room_slot(std::size_t room) const
{
    return *open_.hidden().rooms[room].room;
}

SushiDSP::Room::Arrangement RoomEditor::room(std::size_t room) const
{
    return open_.rig().room_arrangement(room_slot(room));
}

const SushiDSP::room::RoomHost* RoomEditor::room_node(std::size_t room) const
{
    return open_.rig().room_host(room_slot(room));
}

void RoomEditor::arrange_room(std::size_t room, const SushiDSP::Room::Arrangement& arrangement)
{
    open_.attempt(
        [&]
        {
            std::string reason = "There is no such room.";
            if (room >= room_count() ||
                !open_.rig().set_room_arrangement(room_slot(room), arrangement, reason))
            {
                throw std::runtime_error(reason);
            }
        });
}

bool RoomEditor::move_cabinet(std::size_t lane, std::size_t room)
{
    return open_.attempt(
        [&]
        {
            open_.move_cabinet(lane, room);
        });
}

std::optional<RoomEditor::SlotId> RoomEditor::add_microphone(std::size_t room)
{
    std::optional<SlotId> added;
    open_.attempt(
        [&]
        {
            added = open_.add_microphone(room);
        });
    return added;
}
