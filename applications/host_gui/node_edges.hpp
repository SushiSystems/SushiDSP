/**************************************************************************/
/* node_edges.hpp                                                         */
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
 * @file node_edges.hpp
 * @brief Declares which nodes a rig's slots run as, the edges between them and which ones rest.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <map>
#include <set>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/core/parameter_change.hpp>

#include "slot_store.hpp"

/// @brief Names one node a slot runs as: the slot, and true for the power half of an amplifier
/// whose loop is in use.
using NodeKey = std::pair<SlotStore::SlotId, bool>;

/// @brief Holds one edge between two nodes, with the upstream port it reads.
struct NodeEdge
{
        NodeKey from;            ///< Holds the upstream node.
        NodeKey to;              ///< Holds the downstream node.
        std::uint32_t from_port; ///< Holds the upstream node's output port.
};

/// @brief Lists every slot an edge enters at its loop's return.
std::set<SlotStore::SlotId> slots_with_loop(const SlotStore& store);

/// @brief Translates the stored edges into edges between nodes, in stored order.
/// @param looped The slots whose loop is in use.
std::vector<NodeEdge> node_edges(const SlotStore& store,
                                 const std::set<SlotStore::SlotId>& looped);

/// @brief Lists the nodes that need not run because of the slots that are off: those slots' own,
/// the ones only they feed and the ones only they hear.
/// @param edges What node_edges() returned for the same slots.
/// @return The nodes; none for a rig in which every slot is on.
std::set<NodeKey> idle_nodes(const SlotStore& store, const std::set<SlotStore::SlotId>& looped,
                             const std::vector<NodeEdge>& edges);

/// @brief Collapses away every node that is not live: an edge into one is followed through to each
/// live node reachable past it, and duplicate edges are dropped.
/// @param live The nodes of the graph being built.
std::vector<NodeEdge> bridged_edges(const std::vector<NodeEdge>& edges,
                                    const std::map<NodeKey, SushiDSP::NodeHandle>& live);
