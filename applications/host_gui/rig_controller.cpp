/**************************************************************************/
/* rig_controller.cpp                                                     */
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

/** @file rig_controller.cpp
 *  @brief Implements the rig facade as forwarders onto the three bricks it holds.
 *  @author Mustafa Garip
 */

#include "rig_controller.hpp"

#include <utility>

RigController::RigController(const SushiDSP::PrepareInfo& info, ClockSource clock,
                             const SushiDSP::NodeCatalogue& catalogue,
                             SushiDSP::host::AudioFiles& files,
                             SushiDSP::host::HrtfFiles& hrtf_files,
                             SushiDSP::ProgramLoader& programs)
    : graph_(info, std::move(clock), catalogue, files, hrtf_files, programs),
      persistence_(info, graph_, catalogue)
{
}

RigController::SlotId RigController::add_node(const std::string& descriptor_id, bool publish_now)
{
    return graph_.add_node(descriptor_id, publish_now);
}

void RigController::connect(SlotId from, SlotId to, bool publish_now, std::uint32_t from_port,
                            std::uint32_t to_port)
{
    graph_.connect(from, to, publish_now, from_port, to_port);
}

void RigController::remove(SlotId slot, bool publish_now)
{
    graph_.remove(slot, publish_now);
}

void RigController::publish()
{
    graph_.publish();
}

void RigController::set_bypassed(SlotId slot, bool bypassed)
{
    graph_.set_bypassed(slot, bypassed);
}

bool RigController::is_bypassed(SlotId slot) const
{
    return graph_.is_bypassed(slot);
}

void RigController::set_switched_off(SlotId slot, bool switched_off, bool publish_now)
{
    graph_.set_switched_off(slot, switched_off, publish_now);
}

bool RigController::is_switched_off(SlotId slot) const
{
    return graph_.is_switched_off(slot);
}

void RigController::set_parameter(SlotId slot, const char* param_id, float value)
{
    graph_.set_parameter(slot, param_id, value);
}

void RigController::set_input_channel(SlotId slot, std::uint32_t channel, bool publish_now)
{
    graph_.set_input_channel(slot, channel, publish_now);
}

float RigController::get_parameter(SlotId slot, const char* param_id) const
{
    return graph_.get_parameter(slot, param_id);
}

SushiDSP::GearDesign RigController::gear_design(SlotId slot) const
{
    return graph_.gear_design(slot);
}

bool RigController::set_gear_design(SlotId slot, const SushiDSP::GearDesign& design,
                                    std::string& reason_out)
{
    return graph_.set_gear_design(slot, design, reason_out);
}

std::uint64_t RigController::gear_revision(SlotId slot) const
{
    return graph_.gear_revision(slot);
}

std::string RigController::refusal_of(const SushiDSP::GearDesign& design) const
{
    std::string refusal;
    static_cast<void>(graph_.maker().open(design.base, design, refusal));
    return refusal;
}

std::optional<GearInside> RigController::gear_inside(SlotId slot) const
{
    SushiDSP::GearDesign design = graph_.gear_design(slot);
    if (design.base.empty())
    {
        return std::nullopt;
    }
    std::string ignored;
    std::optional<GearInside> inside = graph_.maker().open(design.base, design, ignored);
    if (!inside.has_value() && !design.programs.empty())
    {
        design.programs.clear();
        inside = graph_.maker().open(design.base, design, ignored);
    }
    return inside;
}

bool RigController::has_stopped_program(SlotId slot)
{
    return graph_.has_stopped_program(slot);
}

bool RigController::plays_stock(SlotId slot) const
{
    return graph_.plays_stock(slot);
}

void RigController::set_plays_stock(SlotId slot, bool stock)
{
    graph_.set_plays_stock(slot, stock);
}

std::optional<SushiDSP::BakeReport> RigController::check_gear(SlotId slot,
                                                              std::string& reason_out) const
{
    const SushiDSP::GearDesign design = graph_.gear_design(slot);
    if (!graph_.maker().open(design.base, design, reason_out).has_value())
    {
        return std::nullopt;
    }
    return graph_.maker().check(design.base, design);
}

bool RigController::set_cabinet_design(SlotId slot, const SushiDSP::CabinetDesign& design,
                                       std::string& reason_out)
{
    return graph_.set_cabinet_design(slot, design, reason_out);
}

std::optional<SushiDSP::CabinetResponse> RigController::read_response(const std::string& path,
                                                                      std::string& reason_out)
{
    return graph_.cabinets().read(path, reason_out);
}

std::vector<std::size_t> RigController::missing_responses(const SushiDSP::CabinetDesign& design)
{
    return graph_.cabinets().missing(design);
}

std::vector<std::size_t> RigController::missing_speakers(const SushiDSP::CabinetDesign& design)
{
    return graph_.cabinets().missing_speakers(design);
}

SushiDSP::Ir RigController::render_design(const SushiDSP::CabinetDesign& design)
{
    return graph_.cabinets().render(design);
}

SushiDSP::CabinetDesign RigController::align_design(const SushiDSP::CabinetDesign& design)
{
    return graph_.cabinets().align(design);
}

bool RigController::export_design(const SushiDSP::CabinetDesign& design, const std::string& path,
                                  std::string& reason_out)
{
    return graph_.cabinets().write(design, path, reason_out);
}

std::optional<SushiDSP::PackagedCabinet>
RigController::pack_design(const SushiDSP::CabinetDesign& design, std::string& reason_out)
{
    return graph_.cabinets().pack(design, reason_out);
}

std::optional<SushiDSP::CabinetDesign>
RigController::unpack_design(const SushiDSP::PackagedCabinet& cabinet, std::string& reason_out)
{
    return graph_.cabinets().unpack(cabinet, reason_out);
}

void RigController::set_response_library(const std::string& folder)
{
    graph_.cabinets().set_library(folder);
}

void RigController::reclaim()
{
    graph_.reclaim();
}

std::size_t RigController::dropped_parameter_changes() const
{
    return graph_.dropped_parameter_changes();
}

std::vector<RigController::SlotId> RigController::slot_order() const
{
    return graph_.slot_order();
}

std::vector<SushiDSP::NodeHandle> RigController::nodes_of(SlotId slot) const
{
    return graph_.nodes_of(slot);
}

std::string RigController::descriptor_id(SlotId slot) const
{
    return graph_.descriptor_id(slot);
}

SushiDSP::CabinetDesign RigController::cabinet_design(SlotId slot) const
{
    return graph_.cabinet_design(slot);
}

bool RigController::hosts_room(SlotId slot) const
{
    return graph_.hosts_room(slot);
}

SushiDSP::room::RoomHost* RigController::room_host(SlotId slot)
{
    return graph_.room_host(slot);
}

float RigController::take_peak(SlotId slot)
{
    return graph_.take_peak(slot);
}

SushiDSP::Room::Arrangement RigController::room_arrangement(SlotId slot) const
{
    return graph_.room_arrangement(slot);
}

bool RigController::set_room_arrangement(SlotId slot,
                                         const SushiDSP::Room::Arrangement& arrangement,
                                         std::string& error_out)
{
    return graph_.set_room_arrangement(slot, arrangement, error_out);
}

std::size_t RigController::room_publishes(SlotId slot) const
{
    return graph_.room_publishes(slot);
}

bool RigController::set_hrtf_path(const std::string& path, std::string& error_out)
{
    return graph_.set_hrtf_path(path, error_out);
}

std::string RigController::hrtf_path() const
{
    return graph_.hrtf_path();
}

std::vector<RigController::SlotId> RigController::upstream_of(SlotId slot) const
{
    return graph_.upstream_of(slot);
}

std::vector<std::pair<RigController::SlotId, RigController::SlotId>> RigController::edges() const
{
    return graph_.edges();
}

void RigController::set_shape(const RigShape& shape)
{
    graph_.set_shape(shape);
}

const std::optional<RigShape>& RigController::shape() const noexcept
{
    return graph_.shape();
}

std::optional<LegacyRoom> RigController::take_legacy_room()
{
    return graph_.take_legacy_room();
}

std::vector<SlotGraph::EdgeRecord> RigController::edge_records() const
{
    return graph_.edge_records();
}

std::optional<RigController::SlotSnapshot> RigController::snapshot(SlotId slot) const
{
    return graph_.snapshot(slot);
}

RigController::SlotId RigController::restore(const SlotSnapshot& snapshot, bool publish_now)
{
    return graph_.restore(snapshot, publish_now);
}

void RigController::clear_edges(bool publish_now)
{
    graph_.clear_edges(publish_now);
}

SushiDSP::RigGraph* RigController::active_graph()
{
    return graph_.active_graph();
}

SushiDSP::RtGraphSlot& RigController::graph_slot()
{
    return graph_.graph_slot();
}

void RigController::set_ir_folder(const std::string& path)
{
    graph_.set_ir_folder(path);
}

std::string RigController::ir_folder() const
{
    return graph_.ir_folder();
}

std::string RigController::save_rig_to_json() const
{
    return persistence_.save_to_json();
}

void RigController::load_rig_from_json(const std::string& json_text)
{
    persistence_.load_from_json(json_text);
}
