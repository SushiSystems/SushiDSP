/**************************************************************************/
/* preset_reader.hpp                                                      */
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
 * @file preset_reader.hpp
 * @brief Declares the plan of a rig a preset holds and the function that reads it.
 * @author Mustafa Garip & Sushi Systems
 * @see applications/host_gui/README.md
 */

#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/session/rig_preset/node_catalogue.hpp>

#include "rig_shape.hpp"
#include "slot_graph.hpp"

/// @brief Holds the rig half of a preset, read and checked, so that a graph is touched only once
/// the whole preset has parsed. Every slot is named by its node id in the preset.
struct RigPlan
{
        /// @brief Holds one slot under its node id.
        struct Slot
        {
                int id = 0;                       ///< Holds the node id the preset gives it.
                SlotGraph::SlotSnapshot snapshot; ///< Holds what the slot is rebuilt from.
        };

        /// @brief Holds one edge between two node ids, with its ports.
        struct Edge
        {
                int from = 0;                ///< Holds the upstream node id.
                int to = 0;                  ///< Holds the downstream node id.
                std::uint32_t from_port = 0; ///< Holds the upstream output port.
                std::uint32_t to_port = 0;   ///< Holds the downstream input port.
        };

        int format = 1;                       ///< Holds the format the preset was written in.
        std::vector<Slot> slots;              ///< Holds the slots in the preset's order.
        std::vector<Edge> edges;              ///< Holds the edges in the preset's order.
        std::map<int, nlohmann::json> rooms;  ///< Holds each room node's "room" object.
        nlohmann::json shape;                 ///< Holds the "shape" object; null for none.
        std::string ir_folder;                ///< Holds the folder of the impulse responses.
        std::optional<LegacyRoom> legacy_room; ///< Holds the room a format 1 chain carried.
};

/// @brief Reads the rig half of a preset. A room slot of a format 1 chain is taken out, bridged and
/// kept as the plan's legacy room.
/// @param info The rate and block a node is built at to read its default values.
/// @param catalogue Resolves each node's product; formats 2 and 3 keep a slot of an unlisted one.
/// @throws std::runtime_error if the document is malformed, its format is newer than this build
/// reads, or a room it carries is refused.
RigPlan read_rig_plan(const nlohmann::json& document, const SushiDSP::PrepareInfo& info,
                      const SushiDSP::NodeCatalogue& catalogue);

/// @brief Replaces everything a graph holds with a plan and publishes it once. Slots are numbered
/// afresh in the plan's order.
/// @throws std::runtime_error if the resulting graph does not compile.
void apply_rig_plan(const RigPlan& plan, SlotGraph& graph);
