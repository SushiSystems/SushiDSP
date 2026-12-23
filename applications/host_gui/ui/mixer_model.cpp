/**************************************************************************/
/* mixer_model.cpp                                                        */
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
 * @file mixer_model.cpp
 * @brief Implements the mixer's list of groups and strips.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/mixer_model.hpp"

#include <algorithm>
#include <utility>

namespace ui
{
    namespace
    {
        /// @brief Finds which input of a bus a feeder holds.
        /// @return The place, or nullopt when the feeder is not one of the bus's inputs.
        std::optional<MixerFlags> flags_of(const std::optional<SlotId>& bus,
                                           const std::vector<SlotId>& feeders,
                                           const std::optional<SlotId>& feeder)
        {
            if (!bus.has_value() || !feeder.has_value())
            {
                return std::nullopt;
            }
            const auto found = std::find(feeders.begin(), feeders.end(), *feeder);
            if (found == feeders.end())
            {
                return std::nullopt;
            }
            return MixerFlags{*bus, static_cast<std::size_t>(found - feeders.begin())};
        }

        /// @brief Builds the group of the cabinets' own outputs.
        MixerGroup cabinets(const RigTopology& topology, const HiddenSlots& slots)
        {
            MixerGroup group;
            group.kind = MixerGroupKind::Cabinets;
            group.flags = flags_of(slots.amp_bus, slots.amp_bus_feeders, slots.cabinet_bus);
            group.power = slots.cabinet_bus;
            for (std::size_t lane = 0; lane < slots.cabinet_strips.size(); ++lane)
            {
                if (!slots.cabinet_strips[lane].has_value() || !topology.is_lane_routed(lane))
                {
                    continue;
                }
                const bool line = topology.stage({StageKind::Cabinet, lane}).empty();
                MixerStrip strip;
                strip.kind = line ? MixerStripKind::Line : MixerStripKind::Cabinet;
                strip.label = (line ? "Line " : "Cab ") + std::to_string(lane + 1);
                strip.strip = *slots.cabinet_strips[lane];
                strip.power = strip.strip;
                strip.stereo = true;
                strip.flags =
                    flags_of(slots.cabinet_bus, slots.cabinet_bus_feeders, strip.strip);
                group.strips.push_back(std::move(strip));
            }
            return group;
        }

        /// @brief Builds one room's group.
        /// @param microphones In/out: the microphones counted so far, over every room.
        MixerGroup room(std::size_t number, const RoomSlots& room, const HiddenSlots& slots,
                        std::size_t& microphones)
        {
            MixerGroup group;
            group.kind = MixerGroupKind::Room;
            group.room = number;
            group.flags = flags_of(slots.amp_bus, slots.amp_bus_feeders, room.bus);
            group.power = room.room;
            for (const MicrophoneSlots& microphone : room.microphones)
            {
                MixerStrip strip;
                strip.kind = MixerStripKind::Microphone;
                strip.label = "Mic " + std::to_string(++microphones);
                strip.strip = microphone.strip;
                strip.power = strip.strip;
                strip.microphone = microphone.microphone;
                strip.flags = flags_of(room.bus, room.bus_feeders, microphone.strip);
                if (!strip.flags.has_value())
                {
                    strip.flags = flags_of(room.room_sum, room.room_sum_feeders, microphone.strip);
                    strip.far = strip.flags.has_value();
                }
                group.strips.push_back(std::move(strip));
            }
            if (room.room_strip.has_value())
            {
                MixerStrip strip;
                strip.kind = MixerStripKind::FarMicrophones;
                strip.label = "Far mics";
                strip.strip = *room.room_strip;
                strip.power = strip.strip;
                strip.stereo = true;
                strip.flags = flags_of(room.bus, room.bus_feeders, room.room_strip);
                group.strips.push_back(std::move(strip));
            }
            if (room.listener_strip.has_value())
            {
                MixerStrip strip;
                strip.kind = MixerStripKind::Listener;
                strip.label = "Listener";
                strip.strip = *room.listener_strip;
                strip.power = strip.strip;
                strip.stereo = true;
                strip.flags = flags_of(slots.amp_bus, slots.amp_bus_feeders, room.listener_strip);
                group.strips.push_back(std::move(strip));
            }
            return group;
        }
    } // namespace

    std::string MixerFlags::mute_id() const
    {
        return "mute_" + std::to_string(input);
    }

    std::string MixerFlags::solo_id() const
    {
        return "solo_" + std::to_string(input);
    }

    std::optional<MixerFlags> direct_flags(const HiddenSlots& slots)
    {
        return flags_of(slots.amp_bus, slots.amp_bus_feeders, slots.di_strip);
    }

    std::vector<MixerGroup> mixer_groups(const RigTopology& topology, const HiddenSlots& slots)
    {
        std::vector<MixerGroup> groups;
        if (!slots.amp_bus.has_value())
        {
            return groups;
        }
        groups.push_back(cabinets(topology, slots));
        std::size_t microphones = 0;
        for (std::size_t number = 0; number < slots.rooms.size(); ++number)
        {
            groups.push_back(room(number, slots.rooms[number], slots, microphones));
        }
        if (slots.di_strip.has_value())
        {
            MixerGroup group;
            group.kind = MixerGroupKind::Direct;
            MixerStrip strip;
            strip.kind = MixerStripKind::Direct;
            strip.label = "DI";
            strip.strip = *slots.di_strip;
            strip.power = strip.strip;
            strip.flags = direct_flags(slots);
            group.strips.push_back(std::move(strip));
            groups.push_back(std::move(group));
        }
        if (slots.master_strip.has_value())
        {
            MixerGroup group;
            group.kind = MixerGroupKind::Master;
            MixerStrip strip;
            strip.kind = MixerStripKind::Master;
            strip.label = "Master";
            strip.strip = *slots.master_strip;
            strip.stereo = true;
            group.strips.push_back(std::move(strip));
            groups.push_back(std::move(group));
        }
        return groups;
    }
} // namespace ui
