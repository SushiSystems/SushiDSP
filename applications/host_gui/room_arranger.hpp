/**************************************************************************/
/* room_arranger.hpp                                                      */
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
 * @file room_arranger.hpp
 * @brief Declares where the cabinets and the microphones of a rig stand after an edit of its chain.
 * @author Mustafa Garip & Sushi Systems
 * @see docs/design/GUI_UX_REDESIGN/STUDIO.md
 */

#pragma once

#include <cstddef>
#include <map>
#include <set>
#include <vector>

#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "rig_shape.hpp"
#include "rig_topology.hpp"
#include "rig_transaction.hpp"

/// @brief Holds what an edit knows of the rooms beyond the ones the rig had before it.
struct RoomMemory
{
        /// @brief Holds the room each newly opened room is made like, under its number.
        std::map<std::size_t, SushiDSP::Room::Arrangement> opening;

        /// @brief Holds the cabinets that come back from rest, under their new slots.
        std::vector<SushiDSP::Room::SourcePlacement> cabinets;

        /// @brief Holds the microphones that come back from rest, under their new slots.
        std::vector<SushiDSP::Room::MicrophonePlacement> microphones;
};

/// @brief Gives every room its cabinets and microphones: each where it stood before the edit, a new
/// cabinet in the place of the one it took over, and any other at a default pose.
/// @throws std::runtime_error when a room refuses its arrangement.
void arrange_rooms(const RigTopology& topology, const HiddenSlots& hidden,
                   const RoomMemory& memory, RigTransaction& edit);

/// @brief Lists the microphones that stand closer to one cabinet of a room than to any other.
std::set<ui::SlotId> microphones_at(const SushiDSP::Room::Arrangement& arrangement,
                                    ui::SlotId cabinet);

/// @brief Copies a microphone slot's pattern and proximity switch into its placement.
void read_microphone_gear(const RigController& rig,
                          SushiDSP::Room::MicrophonePlacement& placement);
