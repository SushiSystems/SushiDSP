/**************************************************************************/
/* rig_wiring.hpp                                                         */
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
 * @file rig_wiring.hpp
 * @brief Declares a rig's wiring as data: its edges, its bus feeders and its inputs.
 * @author Mustafa Garip & Sushi Systems
 * @see docs/design/GUI_UX_REDESIGN/RIG_MODEL.md
 */

#pragma once

#include <cstdint>
#include <set>
#include <vector>

#include "rig_shape.hpp"
#include "rig_topology.hpp"
#include "slot_store.hpp"
#include "ui/geometry.hpp"

/// @brief Names one edge of a rig, with the ports it joins.
using RigEdge = SlotStore::Edge;

/// @brief One slot that reads the rig's input, with the input channel it reads.
struct RigInput
{
        ui::SlotId slot = 0;       ///< Holds the slot.
        std::uint32_t channel = 0; ///< Holds the host input channel.
};

/// @brief A rig's wiring: its edges in the order a rig connects them, its inputs, and what feeds
/// each bus input, in input order.
struct RigWiring
{
        std::vector<RigEdge> edges;   ///< Holds every edge.
        std::vector<RigInput> inputs; ///< Holds every slot no edge enters.

        std::vector<ui::SlotId> cabinet_bus_feeders; ///< Holds what feeds the cabinet bus.
        std::vector<ui::SlotId> amp_bus_feeders;     ///< Holds what feeds the amp bus.
        std::vector<std::vector<ui::SlotId>> bus_feeders; ///< Holds what feeds each room's bus.

        /// @brief Holds what feeds each room's sum of far microphones.
        std::vector<std::vector<ui::SlotId>> room_sum_feeders;
};

/// @brief Builds the wiring of a rig: the stages in signal order, each loop's effects between its
/// amplifier's send and return, each cabinet lane through its strip into the cabinet bus and into
/// its room, each room's microphones and listener, the direct path, the amp bus, the master
/// effects and the master strip.
/// @param topology The stages and the rooms of the cabinets; it routes at least one slot.
/// @param hidden The hidden slots, all built that the topology and the microphones need.
/// @param far_microphones The microphones summed on their room's far strip.
/// @return The wiring; applications/host_gui/README.md draws it.
RigWiring wire_rig(const RigTopology& topology, const HiddenSlots& hidden,
                   const std::set<ui::SlotId>& far_microphones);
