/**************************************************************************/
/* rig_graph_builder.hpp                                                  */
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
 * @file rig_graph_builder.hpp
 * @brief Declares the builder that turns a rig's slots and edges into a graph the audio thread runs.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/rig_graph.hpp>
#include <SushiDSP/session/rig_preset/node_catalogue.hpp>

#include "slot_store.hpp"

/// @brief Names the nodes one slot runs as in a built graph.
struct SlotNodes
{
        /// @brief Holds the slot's node; an amplifier's preamp half while its loop is used.
        SushiDSP::NodeHandle main = 0;
        /// @brief Holds the amplifier's power half while its loop is in use.
        std::optional<SushiDSP::NodeHandle> power_amp;
};

/// @brief Builds and compiles a SushiDSP::RigGraph from a SlotStore. Control thread only.
class RigGraphBuilder
{
    public:
        /// @brief Maps each slot to the nodes it runs as.
        using NodesBySlot = std::unordered_map<SlotStore::SlotId, SlotNodes>;

        /// @brief Binds the builder to the rate and block its nodes are prepared at.
        /// @param catalogue Resolves each slot's product; it outlives the builder.
        RigGraphBuilder(const SushiDSP::PrepareInfo& info, const SushiDSP::NodeCatalogue& catalogue);

        /// @brief Builds a graph, skipping any slot whose product the catalogue does not list.
        /// @param apply_bypass True leaves bypassed slots out and bridges around them; false
        /// honours every slot and edge, the shape a preset records.
        /// @param nodes_out Receives the nodes each slot runs as.
        /// @throws std::runtime_error if the edges exceed RigGraph::K_MAX_FAN_IN_OUT or the graph
        /// does not compile.
        std::unique_ptr<SushiDSP::RigGraph> build(const SlotStore& store, bool apply_bypass,
                                                  NodesBySlot& nodes_out) const;

    private:
        using SlotId = SlotStore::SlotId;

        /// @brief Names one node a slot runs as: the slot, and true for the power half of an
        /// amplifier whose loop is in use.
        using NodeKey = std::pair<SlotId, bool>;

        /// @brief Holds one edge between two nodes, with the upstream port it reads.
        struct NodeEdge
        {
                NodeKey from;            ///< Holds the upstream node.
                NodeKey to;              ///< Holds the downstream node.
                std::uint32_t from_port; ///< Holds the upstream node's output port.
        };

        /// @brief Builds the nodes a slot runs as and adds them to a graph.
        /// @param looped True when the slot's loop is in use.
        /// @return The nodes, or nullopt when the catalogue does not know the slot's product.
        std::optional<SlotNodes> add_nodes(SushiDSP::RigGraph& graph, const SlotStore::Slot& slot,
                                           bool looped) const;

        /// @brief Lists every slot an edge enters at its loop's return.
        static std::set<SlotId> slots_with_loop(const SlotStore& store);

        /// @brief Translates the stored edges into edges between nodes.
        /// @param looped The slots whose loop is in use.
        static std::vector<NodeEdge> node_edges(const SlotStore& store,
                                                const std::set<SlotId>& looped);

        /// @brief Collapses away every node that is not live: an edge into one is followed through
        /// to each live node reachable past it, and duplicate edges are dropped.
        /// @param live The nodes of the graph being built.
        static std::vector<NodeEdge>
        bridged_edges(const std::vector<NodeEdge>& edges,
                      const std::map<NodeKey, SushiDSP::NodeHandle>& live);

        SushiDSP::PrepareInfo info_;
        const SushiDSP::NodeCatalogue& catalogue_;
};
