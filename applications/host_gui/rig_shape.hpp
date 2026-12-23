/**************************************************************************/
/* rig_shape.hpp                                                          */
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
 * @file rig_shape.hpp
 * @brief Declares a rig's shape beyond its slots, as plain data: the stages, the rooms, the
 * hidden slots and the stages at rest.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

#include <SushiDSP/nodes/room/room_scene.hpp>

#include "resting_stage.hpp"
#include "rig_topology.hpp"
#include "ui/geometry.hpp"

/// @brief Names one microphone's two slots.
struct MicrophoneSlots
{
        ui::SlotId microphone = 0; ///< Holds the microphone rig element.
        ui::SlotId strip = 0;      ///< Holds the microphone's channel strip.
};

/// @brief Names the hidden slots of one room. An empty member means the slot is not built.
struct RoomSlots
{
        std::optional<ui::SlotId> room;           ///< The room.
        std::optional<ui::SlotId> listener_strip; ///< The listener's stereo strip.
        std::optional<ui::SlotId> bus;            ///< The bus the microphone strips join.
        std::optional<ui::SlotId> room_sum;       ///< The bus that sums the far microphones.
        std::optional<ui::SlotId> room_strip;     ///< The strip of that sum.
        std::vector<MicrophoneSlots> microphones; ///< The microphones in the room's port order.
        std::vector<ui::SlotId> bus_feeders;      ///< What feeds each input of the bus.
        std::vector<ui::SlotId> room_sum_feeders; ///< What feeds each input of the far sum.
};

/// @brief Names every slot a rig holds that no stage of the chain shows: the mixer's strips and
/// buses, and the rooms. An empty member means the slot is not built.
struct HiddenSlots
{
        /// @brief Holds each cabinet lane's stereo strip.
        std::array<std::optional<ui::SlotId>, RigTopology::K_MAX_LANES> cabinet_strips;

        std::optional<ui::SlotId> cabinet_bus;  ///< The bus the cabinet strips join.
        std::optional<ui::SlotId> di_strip;     ///< The direct path's strip.
        std::optional<ui::SlotId> amp_bus;      ///< The bus of the cabinets, the rooms and the DI.
        std::optional<ui::SlotId> master_strip; ///< The strip the rig leaves through.
        std::vector<RoomSlots> rooms;           ///< The rooms, in the topology's order.
        std::vector<ui::SlotId> cabinet_bus_feeders; ///< What feeds each cabinet bus input.
        std::vector<ui::SlotId> amp_bus_feeders;     ///< What feeds each amp bus input.

        /// @brief Counts the microphones of every room.
        std::size_t microphone_count() const noexcept
        {
            std::size_t count = 0;
            for (const RoomSlots& slots : rooms)
            {
                count += slots.microphones.size();
            }
            return count;
        }

        /// @brief Calls a function on every slot this record names as built, feeder lists left out.
        /// @param visit Takes each id by reference.
        template <typename Function> void for_each_slot(Function&& visit)
        {
            const auto maybe = [&visit](std::optional<ui::SlotId>& slot)
            {
                if (slot.has_value())
                {
                    visit(*slot);
                }
            };
            for (std::optional<ui::SlotId>& strip : cabinet_strips)
            {
                maybe(strip);
            }
            maybe(cabinet_bus);
            maybe(di_strip);
            maybe(amp_bus);
            maybe(master_strip);
            for (RoomSlots& slots : rooms)
            {
                maybe(slots.room);
                maybe(slots.listener_strip);
                maybe(slots.bus);
                maybe(slots.room_sum);
                maybe(slots.room_strip);
                for (MicrophoneSlots& microphone : slots.microphones)
                {
                    visit(microphone.microphone);
                    visit(microphone.strip);
                }
            }
        }

        /// @brief Calls a function on every slot id this record names, feeder lists included.
        /// @param rename Takes each id by reference.
        template <typename Function> void for_each_id(Function&& rename)
        {
            for_each_slot(rename);
            const auto all = [&rename](std::vector<ui::SlotId>& ids)
            {
                for (ui::SlotId& id : ids)
                {
                    rename(id);
                }
            };
            all(cabinet_bus_feeders);
            all(amp_bus_feeders);
            for (RoomSlots& slots : rooms)
            {
                all(slots.bus_feeders);
                all(slots.room_sum_feeders);
            }
        }
};

/// @brief Holds the whole shape of a rig beyond its slots, which a preset carries so that a loaded
/// rig is the rig that was saved.
struct RigShape
{
        RigTopology topology; ///< Holds the chain type, the stages and the rooms of the cabinets.
        HiddenSlots hidden;   ///< Holds the hidden slots.

        /// @brief Holds the stages the chain type closed, which open again as they were left.
        std::vector<RestingStage> resting;
};

/// @brief What a preset written before the rooms says about its room: one cabinet heard by one
/// receiver, with a level of its own. A host turns it into an arrangement and strip settings.
struct LegacyRoom
{
        SushiDSP::room::RoomScene scene; ///< Holds the room, its cabinet, listener and microphone.
        bool ears = true;                ///< True when the room was heard by the listener.
        float level_db = 0.0f;           ///< Holds the room's own output level.
        float mix = 1.0f;                ///< Holds the room's dry-wet mix, which nothing keeps.
};
