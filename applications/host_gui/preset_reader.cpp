/**************************************************************************/
/* preset_reader.cpp                                                      */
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
 * @file preset_reader.cpp
 * @brief Implements the reading of the three preset formats and the plan's way into a graph.
 * @author Mustafa Garip & Sushi Systems
 */

#include "preset_reader.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <unordered_map>

#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/core/rig_graph.hpp>
#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_node.hpp>
#include <SushiDSP/nodes/room/starter_scene.hpp>
#include <SushiDSP/session/rig_preset/rig_preset.hpp>

#include "gear_kind.hpp"
#include "host_gui_log_category.hpp"
#include "preset_format.hpp"
#include "rig_shape_codec.hpp"
#include "room_codec.hpp"
#include "slot_codec.hpp"

namespace
{
    /// @brief Reports whether a preset node is a room.
    bool is_room(const nlohmann::json& node_json)
    {
        return node_json.at("type").get<std::string>() == SushiDSP::room::room_descriptor().id;
    }

    /// @brief Reads a slot from the node built for it, whose values are the preset's over the
    /// product's defaults, and from the keys the host adds to its entry.
    SlotGraph::SlotSnapshot built_snapshot(const SushiDSP::AudioNode& node,
                                           const nlohmann::json& node_json,
                                           const SushiDSP::NodeCatalogue& catalogue)
    {
        SlotGraph::SlotSnapshot snapshot;
        snapshot.descriptor_id = node.type_id();
        if (const SushiDSP::NodeDescriptor* const descriptor =
                catalogue.find(snapshot.descriptor_id.c_str()))
        {
            for (std::size_t index = 0; index < descriptor->parameter_count; ++index)
            {
                const char* const id = descriptor->parameters[index].id;
                snapshot.parameters[id] = node.get_parameter(id);
            }
        }
        if (node_json.contains("cabinet_ir"))
        {
            snapshot.cabinet_path = node_json.at("cabinet_ir").get<std::string>();
        }
        if (node_json.contains("bypassed"))
        {
            snapshot.bypassed = node_json.at("bypassed").get<bool>();
        }
        return snapshot;
    }

    /// @brief Builds a preset's nodes in a graph no one hears, to read their values and to refuse
    /// what the rig_preset reader refuses.
    class ScratchRig
    {
        public:
            /// @brief Builds the nodes of a "nodes" document.
            /// @throws std::runtime_error for a node the rig_preset reader refuses.
            ScratchRig(const nlohmann::json& document, const SushiDSP::PrepareInfo& info,
                       const SushiDSP::NodeCatalogue& catalogue)
                : graph_(info.max_block,
                         static_cast<std::uint32_t>(document.at("nodes").size() + 1)),
                  info_(info)
            {
                SushiDSP::deserialize_rig_from_json(
                    graph_, document.dump(), info,
                    [this](SushiDSP::NodeHandle handle, const nlohmann::json& node_json)
                    {
                        const int id = node_json.at("id").get<int>();
                        handle_of_[id] = handle;
                        id_of_[handle] = id;
                    },
                    catalogue);
            }

            /// @brief Refuses a set of edges the graph cannot run.
            /// @throws std::runtime_error when the graph does not compile.
            void compile()
            {
                graph_.compile(info_);
            }

            /// @brief Returns the node built for a node id.
            const SushiDSP::AudioNode& node(int id)
            {
                return *graph_.node(handle_of_.at(id));
            }

            /// @brief Lists the node ids in the order the graph holds them.
            std::vector<int> ids() const
            {
                std::vector<int> result;
                for (const SushiDSP::NodeHandle handle : graph_.nodes())
                {
                    result.push_back(id_of_.at(handle));
                }
                return result;
            }

            /// @brief Lists the node ids that feed one.
            std::vector<int> upstream_of(int id) const
            {
                std::vector<int> result;
                for (const SushiDSP::NodeHandle handle : graph_.upstream_of(handle_of_.at(id)))
                {
                    result.push_back(id_of_.at(handle));
                }
                return result;
            }

        private:
            SushiDSP::RigGraph graph_;
            SushiDSP::PrepareInfo info_;
            std::unordered_map<int, SushiDSP::NodeHandle> handle_of_;
            std::unordered_map<SushiDSP::NodeHandle, int> id_of_;
    };

    /// @brief Reads the room a format 1 chain carried, with its listener, level and mix.
    LegacyRoom legacy_room_from_json(const nlohmann::json& node_json)
    {
        const nlohmann::json& params = node_json.at("params");
        LegacyRoom room;
        room.scene = node_json.contains("room") ? room_scene_from_json(node_json.at("room"))
                                                : SushiDSP::room::starter_scene();
        room.ears = params.value("listener", 0.0f) < 0.5f;
        room.level_db = params.value("level", 0.0f);
        room.mix = params.value("mix", 1.0f);
        return room;
    }

    /// @brief Lists the edges of a format 1 chain with its rooms bridged: what fed a room feeds
    /// what it fed.
    /// @param is_kept Tells whether a node id stays in the chain.
    template <typename Predicate>
    std::vector<RigPlan::Edge> bridged_edges(const ScratchRig& scratch, const Predicate& is_kept)
    {
        std::vector<RigPlan::Edge> edges;
        for (const int id : scratch.ids())
        {
            if (!is_kept(id))
            {
                continue;
            }
            for (const int upstream : scratch.upstream_of(id))
            {
                if (is_kept(upstream))
                {
                    edges.push_back({upstream, id, 0, 0});
                    continue;
                }
                for (const int before_room : scratch.upstream_of(upstream))
                {
                    if (is_kept(before_room))
                    {
                        edges.push_back({before_room, id, 0, 0});
                    }
                }
            }
        }
        return edges;
    }

    /// @brief Reads a format 1 preset: one chain whose edges are the nodes' "inputs" and whose room
    /// is a slot of it.
    void read_format_1(const nlohmann::json& document, const SushiDSP::PrepareInfo& info,
                       const SushiDSP::NodeCatalogue& catalogue, RigPlan& plan)
    {
        ScratchRig scratch(document, info, catalogue);
        scratch.compile();
        std::map<int, const nlohmann::json*> entry_of;
        std::size_t rooms = 0;
        for (const nlohmann::json& node_json : document.at("nodes"))
        {
            entry_of[node_json.at("id").get<int>()] = &node_json;
            if (is_room(node_json) && rooms++ == 0)
            {
                plan.legacy_room = legacy_room_from_json(node_json);
            }
        }
        if (rooms > 1)
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "the preset holds {} rooms; the first becomes the rig's room and "
                        "the others are dropped",
                        rooms);
        }
        const auto is_kept = [&entry_of](int id)
        {
            return !is_room(*entry_of.at(id));
        };
        for (const int id : scratch.ids())
        {
            if (is_kept(id))
            {
                plan.slots.push_back(
                    {id, built_snapshot(scratch.node(id), *entry_of.at(id), catalogue)});
            }
        }
        plan.edges = bridged_edges(scratch, is_kept);
    }

    /// @brief Reports whether the catalogue lists a preset node's product.
    bool is_listed(const nlohmann::json& node_json, const SushiDSP::NodeCatalogue& catalogue)
    {
        return !(node_json.contains("type") && node_json.at("type").is_string() &&
                 node_json.contains("id") && node_json.at("id").is_number_integer() &&
                 catalogue.find(node_json.at("type").get<std::string>().c_str()) == nullptr);
    }

    /// @brief Reads the slots of a format 2 or 3 preset in the file's order, a slot of an unlisted
    /// product with the values it was written with.
    void read_slots(const nlohmann::json& document, const SushiDSP::PrepareInfo& info,
                    const SushiDSP::NodeCatalogue& catalogue, RigPlan& plan)
    {
        nlohmann::json listed = nlohmann::json::object();
        listed["nodes"] = nlohmann::json::array();
        for (const nlohmann::json& entry : document.at("nodes"))
        {
            if (is_listed(entry, catalogue))
            {
                nlohmann::json node_json = entry;
                node_json["inputs"] = nlohmann::json::array();
                listed["nodes"].push_back(node_json);
            }
        }
        ScratchRig scratch(listed, info, catalogue);
        for (const nlohmann::json& entry : document.at("nodes"))
        {
            const int id = entry.at("id").get<int>();
            const bool built = is_listed(entry, catalogue);
            plan.slots.push_back({id, built ? built_snapshot(scratch.node(id), entry, catalogue)
                                            : slot_from_json(entry)});
            if (built && is_room(entry) && entry.contains("room"))
            {
                plan.rooms[id] = entry.at("room");
            }
        }
    }

    /// @brief Reads the edges of a format 2 or 3 preset: "edges" with their ports, or the nodes'
    /// "inputs" when the preset has none.
    std::vector<RigPlan::Edge> edges_from_json(const nlohmann::json& document)
    {
        std::vector<RigPlan::Edge> edges;
        if (!document.contains("edges"))
        {
            for (const nlohmann::json& node_json : document.at("nodes"))
            {
                for (const nlohmann::json& input : node_json.at("inputs"))
                {
                    edges.push_back({input.get<int>(), node_json.at("id").get<int>(), 0, 0});
                }
            }
            return edges;
        }
        for (const nlohmann::json& edge : document.at("edges"))
        {
            edges.push_back({edge.value("from", -1), edge.value("to", -1),
                             edge.value("port", std::uint32_t{0}),
                             edge.value("to_port", std::uint32_t{0})});
        }
        return edges;
    }

    /// @brief Refuses a plan with a room the node would refuse.
    /// @throws std::runtime_error naming what is wrong with the room.
    void check_rooms(const RigPlan& plan)
    {
        for (const auto& [id, room_json] : plan.rooms)
        {
            std::string reason;
            if (!arrangement_from_json(room_json, SlotByPresetId{}).is_valid(reason))
            {
                throw std::runtime_error("RigController: a preset's room: " + reason);
            }
        }
    }
} // namespace

RigPlan read_rig_plan(const nlohmann::json& document, const SushiDSP::PrepareInfo& info,
                      const SushiDSP::NodeCatalogue& catalogue)
{
    RigPlan plan;
    if (!document.contains("format"))
    {
        SD_LOG_INFO(K_HOST_GUI_LOG_CATEGORY,
                    "the preset names no format; it is read as format 1");
    }
    plan.format = document.value("format", 1);
    if (plan.format > K_PRESET_FORMAT || plan.format < 1)
    {
        throw std::runtime_error("RigController: the preset is format " +
                                 std::to_string(plan.format) + "; this build reads formats 1 to " +
                                 std::to_string(K_PRESET_FORMAT));
    }
    if (document.contains("ir_folder"))
    {
        plan.ir_folder = document.at("ir_folder").get<std::string>();
    }
    if (plan.format == 1)
    {
        read_format_1(document, info, catalogue, plan);
        return plan;
    }
    read_slots(document, info, catalogue, plan);
    plan.edges = edges_from_json(document);
    if (document.contains("shape"))
    {
        plan.shape = document.at("shape");
    }
    check_rooms(plan);
    return plan;
}

void apply_rig_plan(const RigPlan& plan, SlotGraph& graph)
{
    graph.clear();
    graph.set_ir_folder(plan.ir_folder);
    SlotByPresetId slot_of;
    for (const RigPlan::Slot& slot : plan.slots)
    {
        slot_of[slot.id] = graph.restore(slot.snapshot, false);
    }
    // A room's rows name their nodes, so its arrangement waits for every slot to have its id.
    for (const auto& [id, room_json] : plan.rooms)
    {
        std::string reason;
        graph.set_room_arrangement(slot_of.at(id), arrangement_from_json(room_json, slot_of),
                                   reason);
    }
    for (const RigPlan::Edge& edge : plan.edges)
    {
        const auto from = slot_of.find(edge.from);
        const auto to = slot_of.find(edge.to);
        if (from != slot_of.end() && to != slot_of.end())
        {
            graph.connect(from->second, to->second, false, edge.from_port, edge.to_port);
        }
    }
    if (!plan.shape.is_null())
    {
        graph.set_shape(rig_shape_from_json(plan.shape, plan.format, slot_of,
                                            [&graph](ui::SlotId slot)
                                            {
                                                return gear_kind_of(graph.descriptor_id(slot));
                                            }));
    }
    if (plan.legacy_room.has_value())
    {
        graph.set_legacy_room(*plan.legacy_room);
    }
    graph.publish();
}
