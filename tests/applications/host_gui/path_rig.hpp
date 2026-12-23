/**************************************************************************/
/* path_rig.hpp                                                           */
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
 * @file path_rig.hpp
 * @brief Declares the rigs of one path the chain tests start from, and what they read of a rig.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "rig_controller.hpp"
#include "rig_topology.hpp"
#include "rig_transaction.hpp"
#include "topology_applier.hpp"

namespace TestSupport
{
    using SlotId = RigController::SlotId;
    using Slots = std::vector<SlotId>;

    inline constexpr const char* K_PEDAL = "sushidsp.tubedreamer";  ///< Names the path's pedal.
    inline constexpr const char* K_AMPLIFIER = "sushidsp.jmc80";    ///< Names its amplifier.
    inline constexpr const char* K_CABINET = "sushidsp.cabinet";    ///< Names its cabinet.

    /// @brief Builds the prepare block every case's rig runs at.
    inline SushiDSP::PrepareInfo test_info()
    {
        return SushiDSP::PrepareInfo{48000.0, 64, 1};
    }

    /// @brief Counts the rig's slots that carry a node type.
    inline std::size_t count_of(const RigController& rig, const std::string& descriptor_id)
    {
        const Slots order = rig.slot_order();
        return static_cast<std::size_t>(
            std::count_if(order.begin(), order.end(),
                          [&](SlotId slot)
                          {
                              return rig.descriptor_id(slot) == descriptor_id;
                          }));
    }

    /// @brief Reports whether the rig holds an edge from an upstream port.
    inline bool has_edge(const RigController& rig, SlotId from, SlotId to, std::uint32_t port = 0)
    {
        const std::vector<SlotGraph::EdgeRecord> edges = rig.edge_records();
        return std::any_of(edges.begin(), edges.end(),
                           [&](const SlotGraph::EdgeRecord& edge)
                           {
                               return edge.from == from && edge.to == to &&
                                      edge.from_port == port;
                           });
    }

    /// @brief Builds a rig of a pedal, an amplifier and a cabinet on one path.
    struct PathRig
    {
            RigController rig;       ///< Holds the rig.
            SlotId pedal = 0;        ///< Holds the pedal.
            SlotId amplifier = 0;    ///< Holds the amplifier.
            SlotId cabinet = 0;      ///< Holds the cabinet.
            RigTopology topology;    ///< Holds the chain.
            TopologyApplier applier; ///< Holds the applier under test.

            /// @param catalogue The catalogue the rig is built on.
            /// @param info The rate, block and channels it runs at.
            explicit PathRig(const SushiDSP::NodeCatalogue& catalogue,
                             const SushiDSP::PrepareInfo& info = test_info())
                : rig(info, {}, catalogue)
            {
                pedal = rig.add_node(K_PEDAL, false);
                amplifier = rig.add_node(K_AMPLIFIER, false);
                cabinet = rig.add_node(K_CABINET, false);
                topology = RigTopology::from_linear_order({{pedal, GearKind::Pedal},
                                                           {amplifier, GearKind::Amplifier},
                                                           {cabinet, GearKind::Cabinet}});
                applier.apply(topology, rig);
            }

            /// @brief Reads the only amp bus.
            SlotId amp_bus() const
            {
                return *applier.hidden().amp_bus;
            }

            /// @brief Reads what stands in a room.
            SushiDSP::Room::Arrangement room(std::size_t number) const
            {
                return rig.room_arrangement(*applier.hidden().rooms[number].room);
            }

            /// @brief Adds a second cabinet to the amplifier, beside the first.
            SlotId add_second_cabinet()
            {
                SlotId second = 0;
                applier.edit(topology, rig,
                             [&](RigTopology& edited, RigTransaction& edit)
                             {
                                 second = edit.add(K_CABINET);
                                 edited.insert({StageKind::Cabinet, 1}, 0, second);
                             });
                return second;
            }
    };

    /// @brief Builds a rig with a second cabinet isolated in a room of its own.
    struct TwoRoomRig : PathRig
    {
            SlotId second = 0; ///< Holds the isolated cabinet.

            /// @param catalogue The catalogue the rig is built on.
            explicit TwoRoomRig(const SushiDSP::NodeCatalogue& catalogue) : PathRig(catalogue)
            {
                second = add_second_cabinet();
                applier.move_cabinet(topology, rig, 1, 1);
            }
    };
} // namespace TestSupport
