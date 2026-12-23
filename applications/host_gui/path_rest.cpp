/**************************************************************************/
/* path_rest.cpp                                                          */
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
 * @file path_rest.cpp
 * @brief Implements the resting and the waking of a closed path.
 * @author Mustafa Garip & Sushi Systems
 */

#include "path_rest.hpp"

#include <cstddef>
#include <optional>

namespace
{
    using ui::SlotId;

    /// @brief Reports whether no other cabinet stands in a cabinet lane's room.
    bool stands_alone(const RigTopology& topology, std::size_t lane)
    {
        for (std::size_t other = 0; other < RigTopology::K_MAX_LANES; ++other)
        {
            if (other != lane && !topology.stage({StageKind::Cabinet, other}).empty() &&
                topology.cabinet_room(other) == topology.cabinet_room(lane))
            {
                return false;
            }
        }
        return true;
    }

    /// @brief Records where the cabinet of a lane stands, with its room when it is alone there.
    std::optional<RestingCabinet> rest_cabinet(const RigController& rig,
                                               const RigTopology& topology,
                                               const HiddenSlots& hidden, std::size_t lane,
                                               SlotId cabinet)
    {
        const std::size_t room = topology.cabinet_room(lane);
        if (room >= hidden.rooms.size() || !hidden.rooms[room].room.has_value())
        {
            return std::nullopt;
        }
        RestingCabinet resting;
        resting.id = cabinet;
        resting.room = rig.room_arrangement(*hidden.rooms[room].room);
        resting.stood_alone = stands_alone(topology, lane);
        if (hidden.cabinet_strips[lane].has_value())
        {
            resting.strip = rig.snapshot(*hidden.cabinet_strips[lane]);
        }
        if (!resting.stood_alone)
        {
            return resting;
        }
        for (const MicrophoneSlots& slots : hidden.rooms[room].microphones)
        {
            const std::optional<SlotSnapshot> microphone = rig.snapshot(slots.microphone);
            const std::optional<SlotSnapshot> strip = rig.snapshot(slots.strip);
            if (microphone.has_value() && strip.has_value())
            {
                resting.microphones.push_back({slots.microphone, *microphone, *strip});
            }
        }
        return resting;
    }

    /// @brief Opens the room a cabinet had to itself, with its microphones.
    void wake_room(const RestingCabinet& resting, std::size_t room, HiddenSlots& hidden,
                   RigTransaction& edit, RoomMemory& memory)
    {
        memory.opening[room] = resting.room;
        if (hidden.rooms.size() <= room)
        {
            hidden.rooms.resize(room + 1);
        }
        for (const RestingMicrophone& microphone : resting.microphones)
        {
            const SushiDSP::Room::MicrophonePlacement* const placed =
                resting.room.find_microphone(microphone.id);
            if (placed == nullptr)
            {
                continue;
            }
            const MicrophoneSlots slots{edit.restore(microphone.microphone),
                                        edit.restore(microphone.strip)};
            hidden.rooms[room].microphones.push_back(slots);
            memory.microphones.push_back(*placed);
            memory.microphones.back().id = slots.microphone;
        }
    }
} // namespace

RestingStage rest_stage(const RigController& rig, const RigTopology& before,
                        const HiddenSlots& hidden, const ClosedStage& closed)
{
    RestingStage resting;
    resting.address = closed.address;
    for (const SlotId slot : closed.slots)
    {
        if (const std::optional<SlotSnapshot> gear = rig.snapshot(slot))
        {
            resting.gear.push_back(*gear);
        }
    }
    if (closed.address.kind == StageKind::Cabinet && !closed.slots.empty())
    {
        resting.cabinet =
            rest_cabinet(rig, before, hidden, closed.address.lane, closed.slots.front());
    }
    return resting;
}

void wake_stage(const RestingStage& resting, RigTopology& topology, HiddenSlots& hidden,
                RigTransaction& edit, RoomMemory& memory)
{
    std::optional<SlotId> first;
    for (const SlotSnapshot& gear : resting.gear)
    {
        const SlotId slot = edit.restore(gear);
        topology.insert(resting.address, topology.stage(resting.address).size(), slot);
        first = first.has_value() ? first : slot;
    }
    if (!first.has_value() || !resting.cabinet.has_value())
    {
        return;
    }
    const RestingCabinet& cabinet = *resting.cabinet;
    const std::size_t lane = resting.address.lane;
    if (const SushiDSP::Room::SourcePlacement* const placed =
            cabinet.room.find_source(cabinet.id))
    {
        memory.cabinets.push_back(*placed);
        memory.cabinets.back().id = *first;
    }
    if (cabinet.strip.has_value() && !hidden.cabinet_strips[lane].has_value())
    {
        hidden.cabinet_strips[lane] = edit.restore(*cabinet.strip);
    }
    const std::size_t room = topology.room_count();
    if (cabinet.stood_alone && topology.set_cabinet_room(lane, room))
    {
        wake_room(cabinet, room, hidden, edit, memory);
    }
}
