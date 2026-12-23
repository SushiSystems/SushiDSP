/**************************************************************************/
/* rig_wiring.cpp                                                         */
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
 * @file rig_wiring.cpp
 * @brief Implements the rig's wiring.
 * @author Mustafa Garip & Sushi Systems
 */

#include "rig_wiring.hpp"

#include <optional>

#include <SushiDSP/nodes/room/room_node.hpp>

#include "effects_loop_ports.hpp"

namespace
{
    using ui::SlotId;

    /// @brief Holds the point a signal has reached: the last slot it passed, or the rig's input.
    struct Tap
    {
            std::optional<SlotId> slot; ///< Holds the slot; empty at the rig's input.
            std::uint32_t channel = 0;  ///< Holds the input channel the signal started from.
            std::uint32_t port = 0;     ///< Holds the slot's output port the signal leaves by.
    };

    /// @brief Collects a wiring edge by edge.
    class Wirer
    {
        public:
            /// @brief Connects a tap to a slot, as an edge or as a slot that reads the rig's input.
            void connect(const Tap& from, SlotId to, std::uint32_t to_port = 0)
            {
                if (from.slot.has_value())
                {
                    wiring.edges.push_back({*from.slot, to, from.port, to_port});
                }
                else
                {
                    wiring.inputs.push_back({to, from.channel});
                }
            }

            /// @brief Runs a signal through a stage's slots.
            /// @return The point the signal has reached.
            Tap chain(Tap from, const std::vector<SlotId>& slots)
            {
                for (const SlotId slot : slots)
                {
                    connect(from, slot);
                    from = Tap{slot};
                }
                return from;
            }

            /// @brief Runs a signal through an amplifier with its loop's effects between the send
            /// and the return, or through whichever of the two the path holds.
            /// @return The point the signal has reached.
            Tap amplify(const Tap& from, const std::vector<SlotId>& amplifier,
                        const std::vector<SlotId>& loop)
            {
                const Tap output = chain(from, amplifier);
                if (amplifier.empty() || loop.empty())
                {
                    return chain(output, loop);
                }
                connect(chain({output.slot, 0, K_LOOP_SEND_PORT}, loop), *output.slot,
                        K_LOOP_RETURN_PORT);
                return output;
            }

            RigWiring wiring; ///< Holds the wiring so far.
    };

    /// @brief Wires one room's microphones and listener, up to the amp bus.
    void wire_room(Wirer& wirer, const RoomSlots& slots, SlotId amp_bus,
                   const std::set<SlotId>& far_microphones)
    {
        using SushiDSP::room::RoomNode;

        std::vector<SlotId> bus_feeders;
        std::vector<SlotId> far_feeders;
        wirer.connect({slots.room, 0, RoomNode::K_LISTENER_PORT}, *slots.listener_strip);
        for (std::size_t index = 0; index < slots.microphones.size(); ++index)
        {
            const MicrophoneSlots& microphone = slots.microphones[index];
            const bool far = far_microphones.count(microphone.microphone) != 0;
            wirer.connect(
                {slots.room, 0, RoomNode::microphone_port(static_cast<std::uint32_t>(index))},
                microphone.microphone);
            wirer.connect({microphone.microphone, 0}, microphone.strip);
            wirer.connect({microphone.strip, 0}, far ? *slots.room_sum : *slots.bus);
            (far ? far_feeders : bus_feeders).push_back(microphone.strip);
        }
        if (!far_feeders.empty())
        {
            wirer.connect({slots.room_sum, 0}, *slots.room_strip);
            wirer.connect({slots.room_strip, 0}, *slots.bus);
            bus_feeders.push_back(*slots.room_strip);
        }
        if (!bus_feeders.empty())
        {
            wirer.connect({slots.bus, 0}, amp_bus);
            wirer.wiring.amp_bus_feeders.push_back(*slots.bus);
        }
        wirer.connect({slots.listener_strip, 0}, amp_bus);
        wirer.wiring.amp_bus_feeders.push_back(*slots.listener_strip);
        wirer.wiring.bus_feeders.push_back(std::move(bus_feeders));
        wirer.wiring.room_sum_feeders.push_back(std::move(far_feeders));
    }
} // namespace

RigWiring wire_rig(const RigTopology& topology, const HiddenSlots& hidden,
                   const std::set<ui::SlotId>& far_microphones)
{
    Wirer wirer;
    const ChainType type = topology.chain_type();
    const std::size_t inputs = RigTopology::lane_count(type, StageKind::Input);

    const Tap head = wirer.chain(wirer.chain(Tap{}, topology.stage({StageKind::Input, 0})),
                                 topology.stage({StageKind::Shared, 0}));
    std::vector<Tap> ends;
    Tap direct;
    for (std::size_t path = 0; path < RigTopology::path_count(type); ++path)
    {
        Tap at = head;
        if (inputs > 1 && path > 0)
        {
            at = wirer.chain(Tap{std::nullopt, static_cast<std::uint32_t>(path)},
                             topology.stage({StageKind::Input, path}));
        }
        at = wirer.chain(at, topology.stage({StageKind::Preamp, path}));
        if (path == 0 && topology.di_tap() == DiTap::Effects)
        {
            direct = at;
        }
        ends.push_back(wirer.amplify(at, topology.stage({StageKind::Amplifier, path}),
                                     topology.stage({StageKind::Loop, path})));
    }

    // A room's input slots are filled in connect order, so its cabinets go in lane by lane.
    for (std::size_t lane = 0; lane < RigTopology::lane_count(type, StageKind::Cabinet); ++lane)
    {
        if (!topology.is_lane_routed(lane))
        {
            continue;
        }
        const std::vector<SlotId>& cabinet = topology.stage({StageKind::Cabinet, lane});
        const Tap end =
            wirer.chain(wirer.chain(ends[RigTopology::path_of_cabinet(type, lane)], cabinet),
                        topology.stage({StageKind::CabinetEffects, lane}));
        const SlotId strip = *hidden.cabinet_strips[lane];
        wirer.connect(end, strip);
        wirer.connect({strip, 0}, *hidden.cabinet_bus);
        wirer.wiring.cabinet_bus_feeders.push_back(strip);
        if (!cabinet.empty())
        {
            wirer.connect(end, *hidden.rooms[topology.cabinet_room(lane)].room);
        }
    }

    const SlotId amp_bus = *hidden.amp_bus;
    wirer.connect({hidden.cabinet_bus, 0}, amp_bus);
    wirer.wiring.amp_bus_feeders.push_back(*hidden.cabinet_bus);
    for (const RoomSlots& slots : hidden.rooms)
    {
        wire_room(wirer, slots, amp_bus, far_microphones);
    }
    if (topology.has_di())
    {
        wirer.connect(wirer.chain(direct, topology.stage({StageKind::DirectInput, 0})),
                      *hidden.di_strip);
        wirer.connect({hidden.di_strip, 0}, amp_bus);
        wirer.wiring.amp_bus_feeders.push_back(*hidden.di_strip);
    }
    wirer.connect(wirer.chain({amp_bus, 0}, topology.stage({StageKind::Master, 0})),
                  *hidden.master_strip);
    return wirer.wiring;
}
