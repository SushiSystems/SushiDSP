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
#include <SushiDSP/foundation/core/modifiable_gear.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/log/log.hpp>

#include "cabinet_shape.hpp"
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
                     SushiDSP::host::HrtfFiles& hrtf_files, SushiDSP::ProgramLoader& programs)
    : catalogue_(catalogue), maker_(info, catalogue, programs), builder_(info, maker_),
      cabinets_(info.sample_rate, files), rooms_(info.sample_rate, std::move(clock), hrtf_files)
{
    publish();
}

SlotGraph::SlotId SlotGraph::add_node(const std::string& descriptor_id, bool publish_now)
{
    const SlotId id = store_.add(descriptor_id, default_parameters(catalogue_, descriptor_id));
    store_.find(id)->gear_revision = ++gear_revisions_;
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

bool SlotGraph::set_cabinet_design(SlotId slot, const SushiDSP::CabinetDesign& design,
                                   std::string& reason_out)
{
    reason_out.clear();
    SlotStore::Slot* const held = store_.find(slot);
    if (held == nullptr)
    {
        reason_out = "no slot " + std::to_string(slot);
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "a cabinet named slot {}, which does not exist; nothing is installed", slot);
        return false;
    }
    const std::optional<SushiDSP::CabinetBuild> before = held->cabinet.build;
    if (!cabinets_.install(slot, *held, design, live_node(slot), reason_out))
    {
        return false;
    }
    if (held->cabinet.build.has_value())
    {
        const SushiDSP::room::CabinetGeometry box = geometry_of(*held->cabinet.build);
        if (!before.has_value() || !same_geometry(geometry_of(*before), box))
        {
            fit_rooms(slot, box);
        }
    }
    return true;
}

void SlotGraph::fit_rooms(SlotId cabinet, const SushiDSP::room::CabinetGeometry& box)
{
    for (const SlotId slot : store_.order())
    {
        if (!rooms_.hosts(slot))
        {
            continue;
        }
        SushiDSP::Room::Arrangement room = rooms_.arrangement(slot);
        const SushiDSP::Room::SourcePlacement* const placed = room.find_source(cabinet);
        if (placed == nullptr || same_geometry(placed->cabinet, box))
        {
            continue;
        }
        fit_box(room, cabinet, box);
        std::string reason;
        if (!rooms_.arrange(slot, room, room_host(slot), reason))
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "room {} refused the new box of cabinet {}: {}; it keeps the old one", slot,
                        cabinet, reason);
        }
    }
}

SushiDSP::GearDesign SlotGraph::gear_design(SlotId slot) const
{
    const SlotStore::Slot* const held = store_.find(slot);
    if (held == nullptr)
    {
        return {};
    }
    SushiDSP::GearDesign design = held->gear;
    design.base = held->descriptor_id;
    design.knobs = held->parameters;
    return design;
}

bool SlotGraph::set_gear_design(SlotId slot, const SushiDSP::GearDesign& design,
                                std::string& reason_out)
{
    SlotStore::Slot* const held = store_.find(slot);
    if (held == nullptr)
    {
        reason_out = "no slot " + std::to_string(slot);
        return false;
    }
    reason_out.clear();
    const bool has_other_code = design.programs != held->gear.programs;
    const bool has_other_circuit = has_other_code || design.parts != held->gear.parts;
    if (has_other_circuit)
    {
        const std::optional<GearInside> inside =
            maker_.open(held->descriptor_id, design, reason_out);
        if (!inside.has_value())
        {
            return false;
        }
        if (has_other_code)
        {
            for (const auto& [param_id, value] : inside->starts)
            {
                held->parameters[param_id] = value;
            }
        }
    }
    held->gear = design;
    held->gear.base.clear();
    held->gear.knobs.clear();
    held->gear_revision = ++gear_revisions_;
    if (has_other_circuit)
    {
        publish();
    }
    return true;
}

std::uint64_t SlotGraph::gear_revision(SlotId slot) const
{
    const SlotStore::Slot* const held = store_.find(slot);
    return held != nullptr ? held->gear_revision : 0;
}

bool SlotGraph::has_stopped_program(SlotId slot)
{
    const std::vector<SushiDSP::NodeHandle> nodes = nodes_of(slot);
    return active_graph_ != nullptr &&
           std::any_of(nodes.begin(), nodes.end(),
                       [this](SushiDSP::NodeHandle handle)
                       {
                           const auto* const gear = dynamic_cast<const SushiDSP::ModifiableGear*>(
                               active_graph_->node(handle));
                           return gear != nullptr && gear->has_stopped_program();
                       });
}

bool SlotGraph::plays_stock(SlotId slot) const
{
    const SlotStore::Slot* const held = store_.find(slot);
    return held != nullptr && held->plays_stock;
}

void SlotGraph::set_plays_stock(SlotId slot, bool stock)
{
    set_flag(slot, &SlotStore::Slot::plays_stock, stock, true);
}

const GearMaker& SlotGraph::maker() const noexcept
{
    return maker_;
}

SlotCabinets& SlotGraph::cabinets() noexcept
{
    return cabinets_;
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

SushiDSP::CabinetDesign SlotGraph::cabinet_design(SlotId slot) const
{
    const SlotStore::Slot* const held = store_.find(slot);
    return held != nullptr ? held->cabinet : SushiDSP::CabinetDesign();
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
    static_cast<SlotState&>(result) = *held;
    result.room_arrangement = rooms_.stored(slot);
    return result;
}

SlotGraph::SlotId SlotGraph::restore(const SlotSnapshot& snapshot, bool publish_now)
{
    const SlotId id = add_node(snapshot.descriptor_id, false);
    SlotStore::Slot& slot = *store_.find(id);
    // Restored values overlay the defaults add_node() seeded; see applications/host_gui/README.md.
    std::map<std::string, float> parameters = std::move(slot.parameters);
    for (const auto& [param_id, value] : snapshot.parameters)
    {
        parameters[param_id] = value;
    }
    static_cast<SlotState&>(slot) = snapshot;
    slot.parameters = std::move(parameters);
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

std::unique_ptr<SushiDSP::RigGraph>
SlotGraph::build_graph(bool as_played, RigGraphBuilder::NodesBySlot& nodes_out) const
{
    return builder_.build(store_, as_played, nodes_out);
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

void SlotGraph::set_flag(SlotId slot, bool SlotStore::Slot::* flag, bool value, bool publish_now)
{
    SlotStore::Slot* const held = store_.find(slot);
    if (held == nullptr || held->*flag == value)
    {
        return;
    }
    held->*flag = value;
    if (!publish_now)
    {
        return;
    }
    try
    {
        publish();
    }
    catch (...)
    {
        held->*flag = !value;
        throw;
    }
}

void SlotGraph::set_bypassed(SlotId slot, bool bypassed)
{
    set_flag(slot, &SlotStore::Slot::bypassed, bypassed, true);
}

void SlotGraph::set_switched_off(SlotId slot, bool switched_off, bool publish_now)
{
    set_flag(slot, &SlotStore::Slot::switched_off, switched_off, publish_now);
}

bool SlotGraph::is_switched_off(SlotId slot) const
{
    const SlotStore::Slot* const held = store_.find(slot);
    return held != nullptr && held->switched_off;
}

bool SlotGraph::is_bypassed(SlotId slot) const
{
    const SlotStore::Slot* const held = store_.find(slot);
    return held != nullptr && held->bypassed;
}
