/**************************************************************************/
/* topology_applier.cpp                                                   */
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
 * @file topology_applier.cpp
 * @brief Implements the class that makes a RigController's slots and edges follow a RigTopology.
 * @author Mustafa Garip & Sushi Systems
 */

#include "topology_applier.hpp"

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>

#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/nodes/microphone/microphone_node.hpp>
#include <SushiDSP/nodes/room/room_node.hpp>
#include <SushiDSP/nodes/routing/bus_node.hpp>
#include <SushiDSP/nodes/routing/channel_strip_node.hpp>
#include <SushiDSP/nodes/routing/stereo_strip_node.hpp>

#include "path_rest.hpp"
#include "rig_wiring.hpp"

namespace
{
    using SlotId = RigController::SlotId;
    using RoomArrangement = SushiDSP::Room::Arrangement;
    using SushiDSP::Room::MicrophonePlacement;

    /// @brief Returns the product of every hidden bus.
    const char* bus_id()
    {
        return SushiDSP::bus_descriptor().id;
    }

    /// @brief Returns the product of a mono strip: a microphone's, the direct path's.
    const char* channel_strip_id()
    {
        return SushiDSP::channel_strip_descriptor().id;
    }

    /// @brief Returns the product of a stereo strip: a cabinet's, a listener's, the master's.
    const char* stereo_strip_id()
    {
        return SushiDSP::stereo_strip_descriptor().id;
    }

    /// @brief Returns the product of a room.
    const char* room_id()
    {
        return SushiDSP::room::room_descriptor().id;
    }

    /// @brief Returns the product of the microphone rig element.
    const char* microphone_id()
    {
        return SushiDSP::microphone_descriptor().id;
    }

    /// @brief Holds the number of inputs a bus carries mute and solo flags for.
    constexpr std::size_t K_BUS_INPUTS = 8;

    /// @brief Reports whether a slot is live in the rig and carries the given descriptor.
    bool is_live_as(const RigController& rig, SlotId slot, const char* descriptor_id)
    {
        return rig.descriptor_id(slot) == descriptor_id;
    }

    /// @brief Reports whether a microphone is summed on its room's far strip.
    bool is_far(const RigController& rig, SlotId microphone)
    {
        return rig.get_parameter(microphone, "room") >= 0.5f;
    }

    /// @brief Returns the name of one bus flag.
    std::string flag_name(const char* kind, std::size_t input)
    {
        return std::string(kind) + "_" + std::to_string(input);
    }

    /// @brief Moves one bus's mute and solo flags to the inputs its feeders now hold. A feeder the
    /// bus did not have starts muted when the set names it.
    void remap_flags(SlotId bus, const std::vector<SlotId>& before,
                     const std::vector<SlotId>& after, const std::set<SlotId>& muted,
                     RigTransaction& edit)
    {
        for (const char* kind : {"mute", "solo"})
        {
            std::array<float, K_BUS_INPUTS> held{};
            for (std::size_t input = 0; input < K_BUS_INPUTS; ++input)
            {
                held[input] = edit.rig().get_parameter(bus, flag_name(kind, input).c_str());
            }
            for (std::size_t input = 0; input < K_BUS_INPUTS; ++input)
            {
                float value = 0.0f;
                if (input < after.size())
                {
                    const auto was = std::find(before.begin(), before.end(), after[input]);
                    const std::size_t index = static_cast<std::size_t>(was - before.begin());
                    if (was != before.end() && index < K_BUS_INPUTS)
                    {
                        value = held[index];
                    }
                    else if (was == before.end() && std::string(kind) == "mute")
                    {
                        value = muted.count(after[input]) != 0 ? 1.0f : 0.0f;
                    }
                }
                if (value != held[input])
                {
                    edit.write(bus, flag_name(kind, input), value);
                }
            }
        }
    }
} // namespace

void TopologyApplier::apply(RigTopology& topology, RigController& rig)
{
    Request request;
    run(topology, rig, request);
}

void TopologyApplier::edit(RigTopology& topology, RigController& rig, const Change& change)
{
    Request request;
    request.change = change;
    run(topology, rig, request);
}

void TopologyApplier::switch_chain_type(RigTopology& topology, RigController& rig, ChainType type)
{
    if (topology.chain_type() == type)
    {
        return;
    }
    Request request;
    request.set_balance = true;
    request.change = [this, &request, type](RigTopology& edited, RigTransaction& edit)
    {
        const RigTopology before = edited;
        const HiddenSlots hidden_before = state_;
        const ChainTypeChange change = edited.set_chain_type(type);
        for (const ClosedStage& closed : change.closed)
        {
            put_to_rest(rest_stage(edit.rig(), before, hidden_before, closed));
        }
        for (const StageAddress& opened : change.opened)
        {
            if (const std::optional<RestingStage> resting = take_from_rest(opened))
            {
                wake_stage(*resting, edited, state_, edit, request.memory);
            }
            else if (opened.lane > 0)
            {
                copy_first_path(edited, opened, edit);
            }
        }
    };
    run(topology, rig, request);
}

void TopologyApplier::copy_first_path(RigTopology& topology, const StageAddress& opened,
                                      RigTransaction& edit)
{
    const std::vector<SlotId> sources = topology.stage({opened.kind, 0});
    for (const SlotId source : sources)
    {
        if (const std::optional<SlotSnapshot> saved = edit.rig().snapshot(source))
        {
            topology.insert(opened, topology.stage(opened).size(), edit.restore(*saved));
        }
    }
}

void TopologyApplier::put_to_rest(RestingStage stage)
{
    static_cast<void>(take_from_rest(stage.address));
    resting_.push_back(std::move(stage));
}

std::optional<RestingStage> TopologyApplier::take_from_rest(const StageAddress& address)
{
    const auto found = std::find_if(resting_.begin(), resting_.end(),
                                    [&address](const RestingStage& stage)
                                    {
                                        return stage.address == address;
                                    });
    if (found == resting_.end())
    {
        return std::nullopt;
    }
    RestingStage taken = std::move(*found);
    resting_.erase(found);
    return taken;
}

void TopologyApplier::move_cabinet(RigTopology& topology, RigController& rig, std::size_t lane,
                                   std::size_t room)
{
    const std::size_t from = topology.cabinet_room(lane);
    if (from == room)
    {
        return;
    }
    const std::vector<SlotId>& slots = topology.stage({StageKind::Cabinet, lane});
    Request request;
    request.move = CabinetMove{from, room,
                               slots.empty() ? std::nullopt : std::optional<SlotId>(slots.front())};
    if (from < state_.rooms.size() && state_.rooms[from].room.has_value())
    {
        request.memory.opening[room] = rig.room_arrangement(*state_.rooms[from].room);
    }
    request.change = [lane, room](RigTopology& edited, RigTransaction&)
    {
        if (!edited.set_cabinet_room(lane, room))
        {
            throw std::runtime_error("There is no such room for that cabinet.");
        }
    };
    run(topology, rig, request);
}

TopologyApplier::SlotId TopologyApplier::add_microphone(RigTopology& topology, RigController& rig,
                                                        std::size_t room)
{
    if (room >= state_.rooms.size())
    {
        throw std::runtime_error("Place gear in the rig before adding a microphone.");
    }
    if (state_.microphone_count() >= RoomArrangement::K_MAX_MICROPHONES)
    {
        throw std::runtime_error("A rig takes at most " +
                                 std::to_string(RoomArrangement::K_MAX_MICROPHONES) +
                                 " microphones.");
    }
    Request request;
    request.add_microphone_to = room;
    run(topology, rig, request);
    return state_.rooms[room].microphones.back().microphone;
}

void TopologyApplier::remove_microphone(RigTopology& topology, RigController& rig,
                                        SlotId microphone)
{
    const bool held = std::any_of(
        state_.rooms.begin(), state_.rooms.end(),
        [microphone](const RoomSlots& room)
        {
            return std::any_of(room.microphones.begin(), room.microphones.end(),
                               [microphone](const MicrophoneSlots& slots)
                               {
                                   return slots.microphone == microphone;
                               });
        });
    if (!held)
    {
        throw std::runtime_error("That slot is not a microphone of a room.");
    }
    Request request;
    request.remove_microphone = microphone;
    run(topology, rig, request);
}

void TopologyApplier::run(RigTopology& topology, RigController& rig, Request& request)
{
    RigTopology topology_before = topology;
    HiddenSlots hidden_before = state_;
    std::vector<RestingStage> resting_before = resting_;
    RigTransaction edit(rig);
    try
    {
        if (request.change)
        {
            request.change(topology, edit);
        }
        place_rooms(topology, rig, request);
        place_hidden(topology, edit, request);
        remove_strays(topology, edit);
        arrange_rooms(topology, state_, request.memory, edit);
        connect(topology, edit);
        rig.publish();
    }
    catch (...)
    {
        for (const auto& [from, to] : edit.roll_back())
        {
            topology_before.replace(from, to);
            const SlotId lost = from;
            const SlotId built = to;
            hidden_before.for_each_id(
                [lost, built](SlotId& id)
                {
                    id = id == lost ? built : id;
                });
        }
        topology = std::move(topology_before);
        state_ = std::move(hidden_before);
        resting_ = std::move(resting_before);
        throw;
    }
    rig.set_shape(RigShape{topology, state_, resting_});
}

void TopologyApplier::place_rooms(RigTopology& topology, const RigController& rig,
                                  Request& request)
{
    state_.rooms.resize(std::max(state_.rooms.size(), topology.room_count()));
    if (request.move.has_value() && request.move->cabinet.has_value() &&
        state_.rooms[request.move->from].room.has_value())
    {
        RoomSlots& from = state_.rooms[request.move->from];
        RoomSlots& to = state_.rooms[request.move->to];
        const std::set<SlotId> carried =
            microphones_at(rig.room_arrangement(*from.room), *request.move->cabinet);
        std::vector<MicrophoneSlots> staying;
        for (const MicrophoneSlots& slots : from.microphones)
        {
            (carried.count(slots.microphone) != 0 ? to.microphones : staying).push_back(slots);
        }
        from.microphones = std::move(staying);
    }

    std::vector<RoomSlots> kept;
    std::map<std::size_t, RoomArrangement> opening;
    for (const std::size_t room : topology.close_empty_rooms())
    {
        const auto made_like = request.memory.opening.find(room);
        if (made_like != request.memory.opening.end())
        {
            opening.emplace(kept.size(), made_like->second);
        }
        kept.push_back(state_.rooms[room]);
    }
    state_.rooms = std::move(kept);
    request.memory.opening = std::move(opening);
}

void TopologyApplier::place_hidden(const RigTopology& topology, RigTransaction& edit,
                                   const Request& request)
{
    if (topology.active_slots().empty())
    {
        // A rig with no gear passes its input through; every hidden slot becomes a stray.
        state_ = HiddenSlots();
        return;
    }

    ensure_slot(state_.cabinet_bus, bus_id(), edit);
    ensure_slot(state_.amp_bus, bus_id(), edit);
    ensure_slot(state_.master_strip, stereo_strip_id(), edit);
    for (std::size_t lane = 0; lane < RigTopology::K_MAX_LANES; ++lane)
    {
        std::optional<SlotId>& strip = state_.cabinet_strips[lane];
        if (!topology.is_lane_routed(lane))
        {
            release_slot(strip, edit);
            continue;
        }
        if (ensure_slot(strip, stereo_strip_id(), edit) || request.set_balance)
        {
            const float side = lane == 0 ? -1.0f : 1.0f;
            edit.write(*strip, "balance",
                       topology.chain_type() == ChainType::Parallel ? side : 0.0f);
        }
    }
    if (topology.has_di())
    {
        ensure_slot(state_.di_strip, channel_strip_id(), edit);
    }
    else
    {
        release_slot(state_.di_strip, edit);
    }

    for (std::size_t room = 0; room < state_.rooms.size(); ++room)
    {
        ensure_slot(state_.rooms[room].room, room_id(), edit);
        ensure_slot(state_.rooms[room].listener_strip, stereo_strip_id(), edit);
        place_microphones(room, edit, request);
    }
}

void TopologyApplier::place_microphones(std::size_t room, RigTransaction& edit,
                                        const Request& request)
{
    RoomSlots& slots = state_.rooms[room];
    std::vector<MicrophoneSlots> kept;
    for (const MicrophoneSlots& microphone : slots.microphones)
    {
        // A microphone the rig lost, with a preset or a rollback, leaves with its strip.
        if (is_live_as(edit.rig(), microphone.microphone, microphone_id()) &&
            is_live_as(edit.rig(), microphone.strip, channel_strip_id()) &&
            request.remove_microphone != microphone.microphone)
        {
            kept.push_back(microphone);
        }
    }
    slots.microphones = std::move(kept);
    if (request.add_microphone_to == room)
    {
        std::optional<SlotId> microphone;
        std::optional<SlotId> strip;
        ensure_slot(microphone, microphone_id(), edit);
        ensure_slot(strip, channel_strip_id(), edit);
        slots.microphones.push_back({*microphone, *strip});
    }

    if (slots.microphones.empty())
    {
        release_slot(slots.bus, edit);
    }
    else
    {
        ensure_slot(slots.bus, bus_id(), edit);
    }
    const bool any_far = std::any_of(slots.microphones.begin(), slots.microphones.end(),
                                     [&edit](const MicrophoneSlots& microphone)
                                     {
                                         return is_far(edit.rig(), microphone.microphone);
                                     });
    if (any_far)
    {
        ensure_slot(slots.room_sum, bus_id(), edit);
        ensure_slot(slots.room_strip, stereo_strip_id(), edit);
    }
    else
    {
        release_slot(slots.room_sum, edit);
        release_slot(slots.room_strip, edit);
    }
}

void TopologyApplier::remove_strays(const RigTopology& topology, RigTransaction& edit)
{
    const std::vector<SlotId> active = topology.active_slots();
    std::set<SlotId> kept(active.begin(), active.end());
    state_.for_each_slot(
        [&kept](SlotId& slot)
        {
            kept.insert(slot);
        });
    for (const SlotId slot : edit.rig().slot_order())
    {
        if (kept.count(slot) == 0)
        {
            edit.remove(slot);
        }
    }
}

bool TopologyApplier::refresh_rooms(RigController& rig, std::string& error_out) const
{
    error_out.clear();
    for (const RoomSlots& slots : state_.rooms)
    {
        if (!slots.room.has_value())
        {
            continue;
        }
        RoomArrangement arrangement = rig.room_arrangement(*slots.room);
        for (const MicrophoneSlots& microphone : slots.microphones)
        {
            if (const MicrophonePlacement* known =
                    arrangement.find_microphone(microphone.microphone))
            {
                MicrophonePlacement placement = *known;
                read_microphone_gear(rig, placement);
                arrangement.update_microphone(placement);
            }
        }
        if (!rig.set_room_arrangement(*slots.room, arrangement, error_out))
        {
            return false;
        }
    }
    return true;
}

void TopologyApplier::connect(const RigTopology& topology, RigTransaction& edit)
{
    if (!state_.amp_bus.has_value())
    {
        edit.connect({});
        return;
    }

    std::set<SlotId> far_microphones;
    std::set<SlotId> muted;
    for (const RoomSlots& slots : state_.rooms)
    {
        for (const MicrophoneSlots& microphone : slots.microphones)
        {
            if (is_far(edit.rig(), microphone.microphone))
            {
                far_microphones.insert(microphone.microphone);
            }
        }
        // A rig sounds as its cabinets do until its rooms and its direct path are brought in.
        muted.insert(*slots.listener_strip);
    }
    if (state_.di_strip.has_value())
    {
        muted.insert(*state_.di_strip);
    }

    const RigWiring wiring = wire_rig(topology, state_, far_microphones);
    for (const RigInput& input : wiring.inputs)
    {
        edit.set_input_channel(input.slot, input.channel);
    }
    edit.connect(wiring.edges);

    remap_flags(*state_.cabinet_bus, state_.cabinet_bus_feeders, wiring.cabinet_bus_feeders,
                {}, edit);
    remap_flags(*state_.amp_bus, state_.amp_bus_feeders, wiring.amp_bus_feeders, muted,
                edit);
    state_.cabinet_bus_feeders = wiring.cabinet_bus_feeders;
    state_.amp_bus_feeders = wiring.amp_bus_feeders;
    for (std::size_t room = 0; room < state_.rooms.size(); ++room)
    {
        RoomSlots& slots = state_.rooms[room];
        if (slots.bus.has_value())
        {
            remap_flags(*slots.bus, slots.bus_feeders, wiring.bus_feeders[room], {}, edit);
        }
        if (slots.room_sum.has_value())
        {
            remap_flags(*slots.room_sum, slots.room_sum_feeders,
                        wiring.room_sum_feeders[room], {}, edit);
        }
        slots.bus_feeders = wiring.bus_feeders[room];
        slots.room_sum_feeders = wiring.room_sum_feeders[room];
    }
}

bool TopologyApplier::ensure_slot(std::optional<SlotId>& slot, const char* descriptor_id,
                                  RigTransaction& edit)
{
    if (slot.has_value() && is_live_as(edit.rig(), *slot, descriptor_id))
    {
        return false;
    }
    const SlotId created = edit.add(descriptor_id);
    if (slot.has_value())
    {
        // The new slot answers for the old one, so a bus finds its feeder's flags again.
        const SlotId old = *slot;
        state_.for_each_id(
            [old, created](SlotId& id)
            {
                id = id == old ? created : id;
            });
    }
    slot = created;
    return true;
}

void TopologyApplier::release_slot(std::optional<SlotId>& slot, RigTransaction& edit)
{
    if (slot.has_value())
    {
        edit.remove(*slot);
        slot.reset();
    }
}

const HiddenSlots& TopologyApplier::hidden() const noexcept
{
    return state_;
}

void TopologyApplier::adopt(const RigShape& shape, const RigController& rig)
{
    const auto keep_live = [&rig](std::optional<SlotId>& slot, const char* descriptor_id)
    {
        if (slot.has_value() && !is_live_as(rig, *slot, descriptor_id))
        {
            slot.reset();
        }
    };
    state_ = shape.hidden;
    resting_ = shape.resting;
    // The cabinet bus keeps a dead id: the bus that replaces it takes its place among the feeders.
    for (std::optional<SlotId>& strip : state_.cabinet_strips)
    {
        keep_live(strip, stereo_strip_id());
    }
    keep_live(state_.di_strip, channel_strip_id());
    keep_live(state_.amp_bus, bus_id());
    keep_live(state_.master_strip, stereo_strip_id());
    for (RoomSlots& room : state_.rooms)
    {
        keep_live(room.room, room_id());
        keep_live(room.listener_strip, stereo_strip_id());
        keep_live(room.bus, bus_id());
        keep_live(room.room_sum, bus_id());
        keep_live(room.room_strip, stereo_strip_id());
    }
}
