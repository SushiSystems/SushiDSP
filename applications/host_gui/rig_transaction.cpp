/**************************************************************************/
/* rig_transaction.cpp                                                    */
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
 * @file rig_transaction.cpp
 * @brief Implements the recording and the undoing of a rig edit.
 * @author Mustafa Garip & Sushi Systems
 */

#include "rig_transaction.hpp"

#include <algorithm>
#include <exception>
#include <optional>
#include <stdexcept>

#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"

namespace
{
    /// @brief Maps an id through a rename table, keeping ids the table does not name.
    RigTransaction::SlotId renamed(const RigTransaction::Renames& renames,
                                   RigTransaction::SlotId slot)
    {
        const auto found = renames.find(slot);
        return found == renames.end() ? slot : found->second;
    }
} // namespace

RigTransaction::RigTransaction(RigController& rig) : rig_(rig), edges_(rig.edge_records())
{
    for (const SlotId slot : rig.slot_order())
    {
        if (rig.hosts_room(slot))
        {
            rooms_.emplace_back(slot, rig.room_arrangement(slot));
        }
    }
}

const RigController& RigTransaction::rig() const noexcept
{
    return rig_;
}

RigTransaction::SlotId RigTransaction::add(const std::string& descriptor_id)
{
    added_.push_back(rig_.add_node(descriptor_id, false));
    return added_.back();
}

RigTransaction::SlotId RigTransaction::restore(const SlotSnapshot& snapshot)
{
    added_.push_back(rig_.restore(snapshot, false));
    return added_.back();
}

bool RigTransaction::set_cabinet(SlotId slot, const std::string& path, std::string& reason_out)
{
    const std::optional<SushiDSP::CabinetResponse> response = rig_.read_response(path, reason_out);
    if (!response.has_value())
    {
        return false;
    }
    SushiDSP::CabinetDesign design;
    design.responses.push_back(*response);
    return rig_.set_cabinet_design(slot, design, reason_out);
}

void RigTransaction::switch_off(SlotId slot)
{
    rig_.set_switched_off(slot, true, false);
}

void RigTransaction::remove(SlotId slot)
{
    std::optional<SlotSnapshot> saved = rig_.snapshot(slot);
    if (!saved.has_value())
    {
        return;
    }
    removed_.emplace_back(slot, std::move(*saved));
    rig_.remove(slot, false);
}

void RigTransaction::write(SlotId slot, const std::string& name, float value)
{
    parameters_.emplace_back(slot, name, rig_.get_parameter(slot, name.c_str()));
    rig_.set_parameter(slot, name.c_str(), value);
}

void RigTransaction::arrange(SlotId room, const SushiDSP::Room::Arrangement& arrangement)
{
    std::string reason;
    if (!rig_.set_room_arrangement(room, arrangement, reason))
    {
        throw std::runtime_error(reason);
    }
}

void RigTransaction::connect(const std::vector<SlotGraph::EdgeRecord>& edges)
{
    rig_.clear_edges(false);
    for (const SlotGraph::EdgeRecord& edge : edges)
    {
        rig_.connect(edge.from, edge.to, false, edge.from_port, edge.to_port);
    }
}

void RigTransaction::set_input_channel(SlotId slot, std::uint32_t channel)
{
    rig_.set_input_channel(slot, channel, false);
}

const SushiDSP::Room::Arrangement* RigTransaction::room_before(SlotId room) const
{
    const auto found = std::find_if(rooms_.begin(), rooms_.end(),
                                    [room](const auto& entry)
                                    {
                                        return entry.first == room;
                                    });
    return found != rooms_.end() ? &found->second : nullptr;
}

const SushiDSP::Room::SourcePlacement* RigTransaction::cabinet_before(SlotId cabinet) const
{
    for (const auto& [room, arrangement] : rooms_)
    {
        if (const SushiDSP::Room::SourcePlacement* found = arrangement.find_source(cabinet))
        {
            return found;
        }
    }
    return nullptr;
}

const SushiDSP::Room::MicrophonePlacement*
RigTransaction::microphone_before(SlotId microphone) const
{
    for (const auto& [room, arrangement] : rooms_)
    {
        if (const SushiDSP::Room::MicrophonePlacement* found =
                arrangement.find_microphone(microphone))
        {
            return found;
        }
    }
    return nullptr;
}

RigTransaction::Renames RigTransaction::roll_back()
{
    for (auto slot = added_.rbegin(); slot != added_.rend(); ++slot)
    {
        if (rig_.snapshot(*slot).has_value())
        {
            rig_.remove(*slot, false);
        }
    }

    Renames renames;
    for (const auto& [slot, saved] : removed_)
    {
        // A slot the transaction itself added and removed was never part of the rig.
        if (std::find(added_.begin(), added_.end(), slot) == added_.end())
        {
            renames[slot] = rig_.restore(saved, false);
        }
    }

    for (SlotGraph::EdgeRecord& edge : edges_)
    {
        edge.from = renamed(renames, edge.from);
        edge.to = renamed(renames, edge.to);
    }
    connect(edges_);
    for (auto entry = parameters_.rbegin(); entry != parameters_.rend(); ++entry)
    {
        const SlotId slot = renamed(renames, std::get<0>(*entry));
        if (rig_.snapshot(slot).has_value())
        {
            rig_.set_parameter(slot, std::get<1>(*entry).c_str(), std::get<2>(*entry));
        }
    }

    for (auto& [room, arrangement] : rooms_)
    {
        for (const auto& [from, to] : renames)
        {
            arrangement.rename(from, to);
        }
        std::string reason;
        if (!rig_.set_room_arrangement(renamed(renames, room), arrangement, reason))
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "putting a room's arrangement back after rolling back a rig edit failed: "
                        "{}; the room keeps the arrangement of the refused edit",
                        reason);
        }
    }

    try
    {
        rig_.publish();
    }
    catch (const std::exception& error)
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "publishing the rig after rolling back an edit with {} removed slots failed: "
                    "{}; the graph published before the edit keeps playing",
                    removed_.size(), error.what());
    }
    return renames;
}
