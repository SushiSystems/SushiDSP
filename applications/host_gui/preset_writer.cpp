/**************************************************************************/
/* preset_writer.cpp                                                      */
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
 * @file preset_writer.cpp
 * @brief Implements the rig half of a preset's writing.
 * @author Mustafa Garip & Sushi Systems
 */

#include "preset_writer.hpp"

#include <algorithm>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

#include <nlohmann/json.hpp>

#include <SushiDSP/foundation/core/rig_graph.hpp>
#include <SushiDSP/session/rig_preset/rig_preset.hpp>

#include "preset_format.hpp"
#include "rig_shape_codec.hpp"
#include "room_codec.hpp"
#include "slot_codec.hpp"

namespace
{
    /// @brief Writes the slots that build a node, through the rig_preset module's writer.
    /// @param handles Receives the id each slot's node carries in the document.
    std::string write_built_nodes(const SlotGraph& graph, const SushiDSP::NodeCatalogue& catalogue,
                                  PresetIdBySlot& handles)
    {
        handles.clear();
        if (graph.slot_order().empty())
        {
            return "{\"nodes\":[]}";
        }

        RigGraphBuilder::NodesBySlot nodes_by_slot;
        const std::unique_ptr<SushiDSP::RigGraph> built = graph.build_graph(false, nodes_by_slot);

        // An amplifier is one node of the document, under the id of its preamp half.
        std::unordered_map<SushiDSP::NodeHandle, SlotGraph::SlotId> slot_by_handle;
        std::unordered_map<SushiDSP::NodeHandle, SushiDSP::NodeHandle> id_of_power_amp;
        for (const auto& [slot, nodes] : nodes_by_slot)
        {
            handles[slot] = nodes.main;
            slot_by_handle[nodes.main] = slot;
            if (nodes.power_amp.has_value())
            {
                id_of_power_amp[*nodes.power_amp] = nodes.main;
            }
        }

        return SushiDSP::serialize_rig_to_json(
            *built,
            [&](SushiDSP::NodeHandle handle, nlohmann::json& node_json)
            {
                for (nlohmann::json& input : node_json.at("inputs"))
                {
                    const auto half = id_of_power_amp.find(input.get<SushiDSP::NodeHandle>());
                    if (half != id_of_power_amp.end())
                    {
                        input = half->second;
                    }
                }
                const auto it = slot_by_handle.find(handle);
                if (it == slot_by_handle.end())
                {
                    return;
                }
                const std::optional<SlotGraph::SlotSnapshot> slot = graph.snapshot(it->second);
                if (!slot.has_value())
                {
                    return;
                }

                write_slot(*slot, node_json);
                if (slot->room_arrangement.has_value())
                {
                    node_json["room"] = arrangement_to_json(*slot->room_arrangement, handles);
                }
            },
            catalogue);
    }

    /// @brief Writes the slots that built no node, because the catalogue does not list their
    /// product, at their place in the slot order.
    /// @param handles Gains the id each such slot carries in the document.
    void append_unavailable_nodes(const SlotGraph& graph, nlohmann::json& document,
                                  PresetIdBySlot& handles)
    {
        // Ids past the largest one the graph handed out cannot collide with a built node's.
        SushiDSP::NodeHandle next_id = 0;
        for (const auto& [slot, handle] : handles)
        {
            next_id = std::max<SushiDSP::NodeHandle>(next_id, handle + 1);
        }

        // The document keeps the slot order, so an unavailable slot is written where it sits.
        nlohmann::json ordered = nlohmann::json::array();
        std::unordered_map<SushiDSP::NodeHandle, nlohmann::json> built_by_id;
        for (nlohmann::json& node_json : document.at("nodes"))
        {
            built_by_id[node_json.at("id").get<SushiDSP::NodeHandle>()] = node_json;
        }
        for (SlotGraph::SlotId slot : graph.slot_order())
        {
            const auto built = handles.find(slot);
            if (built != handles.end())
            {
                ordered.push_back(built_by_id.at(built->second));
                continue;
            }
            const std::optional<SlotGraph::SlotSnapshot> snapshot = graph.snapshot(slot);
            if (!snapshot.has_value())
            {
                continue;
            }
            nlohmann::json node_json = nlohmann::json::object();
            node_json["id"] = next_id;
            node_json["inputs"] = nlohmann::json::array();
            write_slot(*snapshot, node_json);
            ordered.push_back(node_json);
            handles[slot] = next_id++;
        }
        document["nodes"] = ordered;
    }

    /// @brief Writes every edge between two written slots, with its ports.
    nlohmann::json edges_to_json(const SlotGraph& graph, const PresetIdBySlot& handles)
    {
        // The nodes' own "inputs" carry no ports, so the edges are written again with theirs.
        nlohmann::json edges_json = nlohmann::json::array();
        for (const SlotGraph::EdgeRecord& edge : graph.edge_records())
        {
            const auto from = handles.find(edge.from);
            const auto to = handles.find(edge.to);
            if (from == handles.end() || to == handles.end())
            {
                continue;
            }
            nlohmann::json edge_json = nlohmann::json::object();
            edge_json["from"] = from->second;
            edge_json["to"] = to->second;
            edge_json["port"] = edge.from_port;
            edge_json["to_port"] = edge.to_port;
            edges_json.push_back(edge_json);
        }
        return edges_json;
    }
} // namespace

nlohmann::json rig_to_json(const SlotGraph& graph, const SushiDSP::NodeCatalogue& catalogue)
{
    PresetIdBySlot handles;
    nlohmann::json document = nlohmann::json::parse(write_built_nodes(graph, catalogue, handles));
    append_unavailable_nodes(graph, document, handles);
    document["format"] = K_PRESET_FORMAT;
    if (!graph.ir_folder().empty())
    {
        document["ir_folder"] = graph.ir_folder();
    }
    document["edges"] = edges_to_json(graph, handles);
    if (graph.shape().has_value())
    {
        document["shape"] = rig_shape_to_json(*graph.shape(), handles);
    }
    return document;
}
