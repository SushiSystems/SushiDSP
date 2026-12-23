/**************************************************************************/
/* slot_graph.cpp                                                         */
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

/** @file slot_graph.cpp
 *  @brief Implements the rig's edits and the republishing they drive.
 *  @author Mustafa Garip
 */

#include "slot_graph.hpp"

#include <algorithm>
#include <cstring>
#include <map>
#include <utility>

#include <SushiDSP/foundation/core/metered_node.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/nodes/routing/mixer_node.hpp>
#include <SushiDSP/nodes/routing/splitter_node.hpp>

#include "host_gui_log_category.hpp"

namespace
{
    /// @brief Finds a parameter's position in its descriptor's parameters[] array, which is the
    /// index SushiDSP::ParameterChange carries.
    /// @param catalogue Resolves the descriptor id.
    /// @param descriptor_id The owning node's NodeDescriptor id.
    /// @param param_id The parameter's id.
    /// @param out_index Receives the index on success.
    /// @return True if the descriptor and the parameter were both found.
    bool find_parameter_index(const SushiDSP::NodeCatalogue& catalogue,
                              const std::string& descriptor_id, const char* param_id,
                              std::uint16_t& out_index)
    {
        const SushiDSP::NodeDescriptor* descriptor = catalogue.find(descriptor_id.c_str());
        if (descriptor == nullptr)
        {
            return false;
        }
        for (std::size_t p = 0; p < descriptor->parameter_count; ++p)
        {
            if (std::strcmp(param_id, descriptor->parameters[p].id) == 0)
            {
                out_index = static_cast<std::uint16_t>(p);
                return true;
            }
        }
        return false;
    }

    /// @brief Lists a product's parameters at their default values; none for an unlisted one.
    std::map<std::string, float> default_parameters(const SushiDSP::NodeCatalogue& catalogue,
                                                    const std::string& descriptor_id)
    {
        std::map<std::string, float> values;
        const SushiDSP::NodeDescriptor* const descriptor = catalogue.find(descriptor_id.c_str());
        const std::size_t count = descriptor != nullptr ? descriptor->parameter_count : 0u;
        for (std::size_t index = 0; index < count; ++index)
        {
            values[descriptor->parameters[index].id] = descriptor->parameters[index].default_value;
        }
        return values;
    }
} // namespace

SlotGraph::SlotGraph(const SushiDSP::PrepareInfo& info, ClockSource clock,
                     const SushiDSP::NodeCatalogue& catalogue, SushiDSP::host::AudioFiles& files,
                     SushiDSP::host::HrtfFiles& hrtf_files)
    : catalogue_(catalogue), builder_(info, catalogue), cabinets_(info.sample_rate, files),
      rooms_(info.sample_rate, std::move(clock), hrtf_files)
{
    publish();
}

SlotGraph::SlotId SlotGraph::add_node(const std::string& descriptor_id, bool publish_now)
{
    const SlotId id = store_.add(descriptor_id, default_parameters(catalogue_, descriptor_id));
    if (publish_now)
    {
        publish();
    }
    return id;
}

void SlotGraph::connect(SlotId from, SlotId to, bool publish_now, std::uint32_t from_port,
                        std::uint32_t to_port)
{
    store_.connect({from, to, from_port, to_port});
    if (publish_now)
    {
        publish();
    }
}

void SlotGraph::disconnect(SlotId from, SlotId to, bool publish_now)
{
    store_.disconnect(from, to);
    if (publish_now)
    {
        publish();
    }
}

void SlotGraph::remove(SlotId slot, bool publish_now)
{
    store_.remove(slot);
    cabinets_.forget(slot);
    rooms_.forget(slot);
    if (publish_now)
    {
        publish();
    }
}

SlotGraph::SlotId SlotGraph::append(const std::string& descriptor_id)
{
    const SlotId id = add_node(descriptor_id, false);
    store_.chain_last(id);
    publish();
    return id;
}

SlotGraph::SlotId SlotGraph::insert_before(std::optional<SlotId> following,
                                           const std::string& descriptor_id)
{
    const SlotId id = add_node(descriptor_id, false);
    store_.move_before(id, following);
    publish();
    return id;
}

void SlotGraph::move_before(SlotId moved, std::optional<SlotId> following)
{
    store_.move_before(moved, following);
    publish();
}

std::optional<SlotGraph::SlotId> SlotGraph::add_branch(SlotId splitter,
                                                       const std::string& descriptor_id)
{
    if (this->descriptor_id(splitter) != SushiDSP::splitter_descriptor().id ||
        catalogue_.find(descriptor_id.c_str()) == nullptr)
    {
        return std::nullopt;
    }

    const std::vector<SlotId> down = store_.downstream_of(splitter);
    const SlotId branch = add_node(descriptor_id, false);
    store_.connect({splitter, branch, 0, 0});
    if (down.empty())
    {
        // A dangling splitter's one branch is still the graph's only sink, so it needs no mixer.
        publish();
        return branch;
    }

    const SlotStore::BranchEnd end = store_.branch_end(down.front());
    if (end.is_join && this->descriptor_id(end.slot) == SushiDSP::mixer_descriptor().id)
    {
        // The rejoin stays last in chain order, so append() still lands past every branch.
        store_.connect({branch, end.slot, 0, 0});
        store_.order_before(branch, end.slot);
        publish();
        return branch;
    }

    // A branch nothing rejoins is a second sink, which RigGraph::compile() rejects.
    const std::vector<SlotId> after = store_.downstream_of(end.slot);
    const SlotId mixer = add_node(SushiDSP::mixer_descriptor().id, false);
    store_.connect({end.slot, mixer, 0, 0});
    store_.connect({branch, mixer, 0, 0});
    if (!after.empty())
    {
        store_.disconnect(end.slot, after.front());
        store_.connect({mixer, after.front(), 0, 0});
    }
    publish();
    return branch;
}

void SlotGraph::set_parameter(SlotId slot, const char* param_id, float value)
{
    SlotStore::Slot* const held = store_.find(slot);
    if (held == nullptr)
    {
        if (!unknown_slot_reported_)
        {
            unknown_slot_reported_ = true;
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "set_parameter('{}') named slot {}, which does not exist; the write is "
                        "ignored, and further misses stay quiet until a write lands",
                        param_id, slot);
        }
        return;
    }
    held->parameters[param_id] = value;

    std::uint16_t parameter_index = 0;
    if (!find_parameter_index(catalogue_, held->descriptor_id, param_id, parameter_index))
    {
        if (!unknown_parameter_reported_)
        {
            unknown_parameter_reported_ = true;
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "slot {} ({}) has no parameter '{}'; the value is stored for a preset and "
                        "the node never hears it, and further misses stay quiet until a write "
                        "lands",
                        slot, held->descriptor_id, param_id);
        }
        return;
    }
    unknown_slot_reported_ = false;
    unknown_parameter_reported_ = false;

    if (active_graph_ == nullptr)
    {
        return;
    }
    for (const SushiDSP::NodeHandle handle : nodes_of(slot))
    {
        const SushiDSP::ParameterChange change{handle, parameter_index, value};
        if (!active_graph_->push_parameter_change(change))
        {
            ++dropped_parameter_changes_;
        }
    }
}

float SlotGraph::get_parameter(SlotId slot, const char* param_id) const
{
    const SlotStore::Slot* const held = store_.find(slot);
    if (held == nullptr)
    {
        return 0.0f;
    }
    const auto value = held->parameters.find(param_id);
    return value != held->parameters.end() ? value->second : 0.0f;
}

bool SlotGraph::set_cabinet(SlotId slot, const std::string& path)
{
    std::string reason;
    return set_cabinet(slot, path, reason);
}

bool SlotGraph::set_cabinet(SlotId slot, const std::string& path, std::string& reason_out)
{
    reason_out.clear();
    SlotStore::Slot* const held = store_.find(slot);
    if (held == nullptr)
    {
        reason_out = "no slot " + std::to_string(slot);
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "set_cabinet('{}') named slot {}, which does not exist; nothing is installed",
                    path, slot);
        return false;
    }
    return cabinets_.install(slot, *held, path, live_node(slot), reason_out);
}

void SlotGraph::reclaim()
{
    graph_slot_.reclaim();
    for (const SlotId slot : store_.order())
    {
        if (SushiDSP::AudioNode* const node = live_node(slot))
        {
            SlotCabinets::reclaim(*node);
            rooms_.reclaim(slot, *node);
        }
    }
}

std::size_t SlotGraph::dropped_parameter_changes() const
{
    return dropped_parameter_changes_;
}

std::vector<SlotGraph::SlotId> SlotGraph::slot_order() const
{
    return store_.order();
}

std::string SlotGraph::descriptor_id(SlotId slot) const
{
    const SlotStore::Slot* const held = store_.find(slot);
    return held != nullptr ? held->descriptor_id : std::string();
}

std::string SlotGraph::cabinet_path(SlotId slot) const
{
    const SlotStore::Slot* const held = store_.find(slot);
    return held != nullptr ? held->cabinet_path : std::string();
}

bool SlotGraph::hosts_cabinet(SlotId slot) const
{
    return cabinets_.hosts(slot);
}

bool SlotGraph::hosts_room(SlotId slot) const
{
    return rooms_.hosts(slot);
}

SushiDSP::AudioNode* SlotGraph::live_node(SlotId slot)
{
    const auto nodes = slot_nodes_.find(slot);
    return nodes != slot_nodes_.end() && active_graph_ != nullptr
               ? active_graph_->node(nodes->second.main)
               : nullptr;
}

SushiDSP::room::RoomHost* SlotGraph::room_host(SlotId slot)
{
    return dynamic_cast<SushiDSP::room::RoomHost*>(live_node(slot));
}

float SlotGraph::take_peak(SlotId slot)
{
    SushiDSP::MeteredNode* const node = dynamic_cast<SushiDSP::MeteredNode*>(live_node(slot));
    return node != nullptr ? node->take_peak() : 0.0f;
}

SushiDSP::Room::Arrangement SlotGraph::room_arrangement(SlotId slot) const
{
    return rooms_.arrangement(slot);
}

bool SlotGraph::set_room_arrangement(SlotId slot, const SushiDSP::Room::Arrangement& arrangement,
                                     std::string& error_out)
{
    if (store_.find(slot) == nullptr)
    {
        error_out = "no slot with that id";
        return false;
    }
    return rooms_.arrange(slot, arrangement, room_host(slot), error_out);
}

SushiDSP::room::RoomScene SlotGraph::room_scene(SlotId slot) const
{
    return rooms_.scene(slot);
}

bool SlotGraph::set_room_scene(SlotId slot, const SushiDSP::room::RoomScene& scene,
                               std::string& error_out)
{
    if (store_.find(slot) == nullptr)
    {
        error_out = "no slot with that id";
        return false;
    }
    return rooms_.set_scene(slot, scene, room_host(slot), error_out);
}

std::size_t SlotGraph::room_publishes(SlotId slot) const
{
    return rooms_.publishes(slot);
}

bool SlotGraph::set_hrtf_path(const std::string& path, std::string& error_out)
{
    SlotRooms::LiveRooms live;
    for (const SlotId slot : store_.order())
    {
        if (SushiDSP::room::RoomHost* const host = room_host(slot))
        {
            live.emplace_back(slot, host);
        }
    }
    return rooms_.load_hrtf(path, live, error_out);
}

std::string SlotGraph::hrtf_path() const
{
    return rooms_.hrtf_path();
}

std::vector<SlotGraph::SlotId> SlotGraph::upstream_of(SlotId slot) const
{
    return store_.upstream_of(slot);
}

std::vector<std::pair<SlotGraph::SlotId, SlotGraph::SlotId>> SlotGraph::edges() const
{
    std::vector<std::pair<SlotId, SlotId>> result;
    result.reserve(store_.edges().size());
    for (const EdgeRecord& edge : store_.edges())
    {
        result.emplace_back(edge.from, edge.to);
    }
    return result;
}

std::vector<SlotGraph::EdgeRecord> SlotGraph::edge_records() const
{
    return store_.edges();
}

std::optional<SlotGraph::SlotSnapshot> SlotGraph::snapshot(SlotId slot) const
{
    const SlotStore::Slot* const held = store_.find(slot);
    if (held == nullptr)
    {
        return std::nullopt;
    }
    SlotSnapshot result;
    result.descriptor_id = held->descriptor_id;
    result.parameters = held->parameters;
    result.cabinet_path = held->cabinet_path;
    result.bypassed = held->bypassed;
    result.room_arrangement = rooms_.stored(slot);
    return result;
}

SlotGraph::SlotId SlotGraph::restore(const SlotSnapshot& snapshot, bool publish_now)
{
    const SlotId id = add_node(snapshot.descriptor_id, false);
    SlotStore::Slot& slot = *store_.find(id);
    // Restored values overlay the defaults add_node() seeded; see applications/host_gui/README.md.
    for (const auto& [param_id, value] : snapshot.parameters)
    {
        slot.parameters[param_id] = value;
    }
    slot.cabinet_path = snapshot.cabinet_path;
    slot.bypassed = snapshot.bypassed;
    rooms_.store(id, snapshot.room_arrangement);
    if (publish_now)
    {
        publish();
    }
    return id;
}

void SlotGraph::clear_edges(bool publish_now)
{
    store_.clear_edges();
    if (publish_now)
    {
        publish();
    }
}

void SlotGraph::clear()
{
    store_.clear();
    cabinets_.clear();
    rooms_.clear();
    shape_.reset();
    legacy_room_.reset();
    unavailable_reported_.clear();
}

void SlotGraph::set_shape(const RigShape& shape)
{
    shape_ = shape;
}

const std::optional<RigShape>& SlotGraph::shape() const noexcept
{
    return shape_;
}

void SlotGraph::set_legacy_room(const LegacyRoom& legacy)
{
    legacy_room_ = legacy;
}

std::optional<LegacyRoom> SlotGraph::take_legacy_room()
{
    std::optional<LegacyRoom> taken = std::move(legacy_room_);
    legacy_room_.reset();
    return taken;
}

SushiDSP::RigGraph* SlotGraph::active_graph()
{
    return active_graph_;
}

SushiDSP::RtGraphSlot& SlotGraph::graph_slot()
{
    return graph_slot_;
}

void SlotGraph::set_ir_folder(const std::string& path)
{
    ir_folder_ = path;
}

std::string SlotGraph::ir_folder() const
{
    return ir_folder_;
}

void SlotGraph::set_input_source(RigInputSource source)
{
    input_source_.store(source, std::memory_order_relaxed);
}

std::unique_ptr<SushiDSP::RigGraph>
SlotGraph::build_graph(bool apply_bypass, RigGraphBuilder::NodesBySlot& nodes_out) const
{
    return builder_.build(store_, apply_bypass, nodes_out);
}

std::vector<SushiDSP::NodeHandle> SlotGraph::nodes_of(SlotId slot) const
{
    const auto found = slot_nodes_.find(slot);
    if (found == slot_nodes_.end())
    {
        return {};
    }
    std::vector<SushiDSP::NodeHandle> result{found->second.main};
    if (found->second.power_amp.has_value())
    {
        result.push_back(*found->second.power_amp);
    }
    return result;
}

void SlotGraph::report_unavailable()
{
    for (const SlotId id : store_.order())
    {
        const std::string product = descriptor_id(id);
        if (catalogue_.find(product.c_str()) == nullptr && unavailable_reported_.insert(id).second)
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "slot {} names descriptor '{}', which this build does not list; the slot "
                        "is kept with its values, builds no node and passes audio through",
                        id, product);
        }
    }
}

void SlotGraph::apply_parameters(SushiDSP::RigGraph& graph, SlotId slot, const SlotNodes& nodes)
{
    std::vector<SushiDSP::AudioNode*> halves{graph.node(nodes.main)};
    if (nodes.power_amp.has_value())
    {
        halves.push_back(graph.node(*nodes.power_amp));
    }
    for (const auto& [param_id, value] : store_.find(slot)->parameters)
    {
        for (SushiDSP::AudioNode* const node : halves)
        {
            node->set_parameter_for_control_thread(param_id.c_str(), value);
        }
    }
}

void SlotGraph::publish()
{
    RigGraphBuilder::NodesBySlot fresh_nodes;
    std::unique_ptr<SushiDSP::RigGraph> graph = builder_.build(store_, true, fresh_nodes);
    report_unavailable();
    slot_nodes_ = std::move(fresh_nodes);
    active_graph_ = graph.get();

    for (const SlotId id : store_.order())
    {
        SushiDSP::AudioNode* const node = live_node(id);
        if (node == nullptr)
        {
            continue;
        }
        apply_parameters(*graph, id, slot_nodes_.at(id));
        cabinets_.node_built(id, *node);
        cabinets_.restore(id, *store_.find(id), *node);
        rooms_.node_built(id, *node);
        rooms_.restore(id, *node);
    }
    graph_slot_.publish(std::move(graph));
}

void SlotGraph::set_input_channel(SlotId slot, std::uint32_t channel, bool publish_now)
{
    SlotStore::Slot* const held = store_.find(slot);
    if (held == nullptr || held->input_channel == channel)
    {
        return;
    }
    held->input_channel = channel;
    if (publish_now)
    {
        publish();
    }
}

void SlotGraph::set_bypassed(SlotId slot, bool bypassed)
{
    SlotStore::Slot* const held = store_.find(slot);
    if (held == nullptr || held->bypassed == bypassed)
    {
        return;
    }
    const bool previous = std::exchange(held->bypassed, bypassed);
    try
    {
        publish();
    }
    catch (...)
    {
        held->bypassed = previous;
        throw;
    }
}

bool SlotGraph::is_bypassed(SlotId slot) const
{
    const SlotStore::Slot* const held = store_.find(slot);
    return held != nullptr && held->bypassed;
}
