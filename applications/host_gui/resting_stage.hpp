/**************************************************************************/
/* resting_stage.hpp                                                      */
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
 * @file resting_stage.hpp
 * @brief Declares what is kept of a stage while the chain type does not open it.
 * @author Mustafa Garip & Sushi Systems
 * @see docs/design/GUI_UX_REDESIGN/RIG_MODEL.md
 */

#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "rig_topology.hpp"
#include "slot_snapshot.hpp"

/// @brief Holds a microphone that left with the room a resting cabinet stood alone in.
struct RestingMicrophone
{
        std::uint64_t id = 0;    ///< Holds its identity in the resting arrangement.
        SlotSnapshot microphone; ///< Holds the microphone.
        SlotSnapshot strip;      ///< Holds its channel strip.
};

/// @brief Holds where a resting cabinet stood.
struct RestingCabinet
{
        std::uint64_t id = 0;                         ///< Holds its identity in the arrangement.
        SushiDSP::Room::Arrangement room;             ///< Holds the room it stood in.
        bool stood_alone = false;                     ///< Marks a room that closed with it.
        std::vector<RestingMicrophone> microphones;   ///< Holds that room's microphones.
        std::optional<SlotSnapshot> strip;            ///< Holds the cabinet's mixer strip.
};

/// @brief Holds one stage of a closed path: its gear, and where its cabinet stood.
struct RestingStage
{
        StageAddress address;                  ///< Holds the stage.
        std::vector<SlotSnapshot> gear;        ///< Holds its gear in signal order; may be empty.
        std::optional<RestingCabinet> cabinet; ///< Holds the cabinet's place, for a cabinet stage.
};
