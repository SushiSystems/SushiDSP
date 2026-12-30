/**************************************************************************/
/* rig_editor.cpp                                                         */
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
 * @file rig_editor.cpp
 * @brief Implements the edits a person makes to a rig.
 * @author Mustafa Garip & Sushi Systems
 */

#include "rig_editor.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <stdexcept>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_node.hpp>
#include <SushiDSP/nodes/jmc80/jmc80.hpp>
#include <SushiDSP/nodes/tubedreamer/tube_dreamer.hpp>

#include "gear_kind.hpp"
#include "host_gui_log_category.hpp"
#include "legacy_room_migration.hpp"

namespace
{
    /// @brief Names the gear a new rig starts from, in signal order.
    std::array<const char*, 3> starter_gear()
    {
        return {SushiDSP::tube_dreamer_descriptor().id, SushiDSP::jmc80_descriptor().id,
                SushiDSP::cabinet_descriptor().id};
    }

    /// @brief Holds where a double click puts new gear: a free place, or a slot to exchange.
    struct Target
    {
            StageAddress address;                       ///< Holds the stage.
            std::size_t index = 0;                      ///< Holds the place in it.
            std::optional<RigEditor::SlotId> exchanged; ///< Holds the slot it takes over.
    };

    /// @brief Chooses the place a double click on a product means.
    std::optional<Target> target_of(const RigTopology& topology, GearKind kind,
                                    std::optional<RigEditor::SlotId> selected)
    {
        const std::optional<StageAddress> current =
            selected.has_value() ? topology.find(*selected) : std::nullopt;
        if (current.has_value() && RigTopology::accepts(current->kind, kind))
        {
            const std::vector<RigEditor::SlotId>& slots = topology.stage(*current);
            if (!is_effect(kind))
            {
                return Target{*current, 0, selected};
            }
            if (topology.has_room(*current))
            {
                const auto at = std::find(slots.begin(), slots.end(), *selected);
                return Target{*current, static_cast<std::size_t>(at - slots.begin()) + 1,
                              std::nullopt};
            }
        }
        std::optional<Target> taken;
        for (const StageAddress& address : topology.stages())
        {
            if (address.kind == StageKind::DirectInput ||
                !RigTopology::accepts(address.kind, kind))
            {
                continue;
            }
            const std::vector<RigEditor::SlotId>& slots = topology.stage(address);
            if (topology.has_room(address))
            {
                return Target{address, slots.size(), std::nullopt};
            }
            if (!taken.has_value() && !slots.empty())
            {
                taken = Target{address, 0, slots.front()};
            }
        }
        return taken;
    }
} // namespace

RigEditor::RigEditor(std::string default_cabinet_path, const SushiDSP::host::AudioFiles& files)
    : default_cabinet_path_(std::move(default_cabinet_path)), files_(files)
{

}

std::string RigEditor::open(RigController& rig)
{
    rig_ = &rig;
    applier_ = TopologyApplier();
    topology_ = RigTopology();
    selected_.reset();
    error_.clear();
    std::string note;
    const bool opened = attempt(
        [&]
        {
            if (rig.shape().has_value())
            {
                const RigShape shape = *rig.shape();
                topology_ = shape.topology;
                applier_.adopt(shape, rig);
            }
            else
            {
                std::vector<std::pair<SlotId, GearKind>> order;
                for (const SlotId slot : rig.slot_order())
                {
                    const GearKind kind = gear_kind_of(rig.descriptor_id(slot));
                    if (kind != GearKind::Hidden)
                    {
                        order.emplace_back(slot, kind);
                    }
                }
                topology_ = RigTopology::from_linear_order(order);
            }
            applier_.apply(topology_, rig);
            if (const std::optional<LegacyRoom> legacy = rig.take_legacy_room())
            {
                migrate_legacy_room(*legacy, applier_, topology_, rig);
                note = "The preset's room was moved into the rig's first room.";
            }
        });
    return opened ? note : error_;
}

void RigEditor::place_starter_gear()
{
    if (!topology_.active_slots().empty())
    {
        return;
    }
    attempt(
        [&]
        {
            applier_.edit(topology_, *rig_,
                          [&](RigTopology& edited, RigTransaction& edit)
                          {
                              for (const char* id : starter_gear())
                              {
                                  const SlotId slot = create(id, edit);
                                  edited.append(0, slot, gear_kind_of(id));
                              }
                          });
            rig_->set_bypassed(topology_.stage({StageKind::Preamp, 0}).front(), true);
            selected_ = topology_.stage({StageKind::Amplifier, 0}).front();
        });
}

const RigTopology& RigEditor::topology() const noexcept
{
    return topology_;
}

const HiddenSlots& RigEditor::hidden() const noexcept
{
    return applier_.hidden();
}

const std::string& RigEditor::error() const noexcept
{
    return error_;
}

void RigEditor::clear_error() noexcept
{
    error_.clear();
}

std::optional<RigEditor::SlotId> RigEditor::selected() const
{
    if (selected_.has_value() && topology_.find(*selected_).has_value())
    {
        return selected_;
    }
    for (const StageAddress& address : topology_.stages())
    {
        if (address.kind == StageKind::Amplifier && !topology_.stage(address).empty())
        {
            return topology_.stage(address).front();
        }
    }
    const std::vector<SlotId> slots = topology_.active_slots();
    return slots.empty() ? std::nullopt : std::optional<SlotId>(slots.front());
}

void RigEditor::select(std::optional<SlotId> slot) noexcept
{
    selected_ = slot;
}

std::optional<std::size_t> RigEditor::gear_of(SlotId slot) const
{
    std::optional<SushiDSP::room::CabinetKind> cabinet;
    if (const std::optional<SlotId> room = room_of(slot))
    {
        const SushiDSP::Room::Arrangement arrangement = rig_->room_arrangement(*room);
        const SushiDSP::Room::SourcePlacement* source = arrangement.find_source(slot);
        SushiDSP::room::CabinetKind kind = SushiDSP::room::CabinetKind::FourByTwelve;
        if (source != nullptr && SushiDSP::room::cabinet_kind_of(source->cabinet, kind))
        {
            cabinet = kind;
        }
    }
    return find_gear(rig_->descriptor_id(slot), cabinet);
}

void RigEditor::place(const GearItem& gear, const StageAddress& address,
                      std::size_t index)
{
    attempt(
        [&]
        {
            SlotId placed = 0;
            applier_.edit(topology_, *rig_,
                          [&](RigTopology& edited, RigTransaction& edit)
                          {
                              placed = create(gear.product, edit);
                              if (!RigTopology::accepts(address.kind, gear.kind) ||
                                  !edited.insert(address, index, placed))
                              {
                                  throw std::runtime_error("That place is taken.");
                              }
                          });
            selected_ = placed;
            if (gear.cabinet.has_value())
            {
                fit_cabinet(placed, *gear.cabinet);
            }
        });
}

void RigEditor::add(const GearItem& gear)
{
    const std::optional<Target> target = target_of(topology_, gear.kind, selected());
    if (!target.has_value())
    {
        error_ = "This chain has no place for that gear.";
        return;
    }
    if (target->exchanged.has_value())
    {
        exchange(*target->exchanged, gear);
        return;
    }
    place(gear, target->address, target->index);
}

void RigEditor::exchange(SlotId slot, const GearItem& gear)
{
    attempt(
        [&]
        {
            const std::string current = rig_->descriptor_id(slot);
            if (!is_exchangeable(gear.kind, gear_kind_of(current)))
            {
                throw std::runtime_error("That place takes another kind of gear.");
            }
            SlotId placed = slot;
            if (gear.product != current || !gear.cabinet.has_value())
            {
                applier_.edit(topology_, *rig_,
                              [&](RigTopology& edited, RigTransaction& edit)
                              {
                                  placed = create(gear.product, edit);
                                  edited.replace(slot, placed);
                              });
            }
            selected_ = placed;
            if (gear.cabinet.has_value())
            {
                fit_cabinet(placed, *gear.cabinet);
            }
        });
}

void RigEditor::step_gear(SlotId slot, int step)
{
    const std::optional<std::size_t> current = gear_of(slot);
    if (!current.has_value())
    {
        return;
    }
    const std::vector<GearItem>& items = gear_catalogue();
    const std::size_t forward = step < 0 ? items.size() - 1 : 1;
    std::size_t next = *current;
    do
    {
        next = (next + forward) % items.size();
    } while (next != *current &&
             (items[next].kind != items[*current].kind || !items[next].is_offered));
    if (next != *current)
    {
        exchange(slot, items[next]);
    }
}

void RigEditor::move(SlotId slot, const StageAddress& address,
                     std::size_t index)
{
    const std::vector<SlotId>& slots = topology_.stage(address);
    const auto held = std::find(slots.begin(), slots.end(), slot);
    const bool from_before =
        held != slots.end() && static_cast<std::size_t>(held - slots.begin()) < index;
    const std::size_t landing = from_before ? index - 1 : index;
    if (held != slots.end() && static_cast<std::size_t>(held - slots.begin()) == landing)
    {
        return;
    }
    const bool moved = attempt(
        [&]
        {
            applier_.edit(topology_, *rig_,
                          [&](RigTopology& edited, RigTransaction&)
                          {
                              const GearKind kind = gear_kind_of(rig_->descriptor_id(slot));
                              if (!RigTopology::accepts(address.kind, kind) ||
                                  !edited.move(slot, address, landing))
                              {
                                  throw std::runtime_error("That place is taken.");
                              }
                          });
        });
    if (moved)
    {
        selected_ = slot;
    }
}

void RigEditor::swap(SlotId first, SlotId second)
{
    if (first == second)
    {
        return;
    }
    const bool swapped = attempt(
        [&]
        {
            if (!is_exchangeable(gear_kind_of(rig_->descriptor_id(first)),
                                 gear_kind_of(rig_->descriptor_id(second))))
            {
                throw std::runtime_error("That place takes another kind of gear.");
            }
            applier_.edit(topology_, *rig_,
                          [&](RigTopology& edited, RigTransaction&)
                          {
                              edited.swap(first, second);
                          });
        });
    if (swapped)
    {
        selected_ = first;
    }
}

void RigEditor::remove(SlotId slot)
{
    attempt(
        [&]
        {
            applier_.edit(topology_, *rig_,
                          [slot](RigTopology& edited, RigTransaction&)
                          {
                              edited.remove(slot);
                          });
        });
}

void RigEditor::toggle_bypass(SlotId slot)
{
    attempt(
        [&]
        {
            rig_->set_bypassed(slot, !rig_->is_bypassed(slot));
        });
}

void RigEditor::copy_settings(SlotId slot)
{
    if (const std::optional<RigController::SlotSnapshot> saved = rig_->snapshot(slot))
    {
        copied_product_ = saved->descriptor_id;
        copied_values_.clear();
        copied_values_.insert(saved->parameters.begin(), saved->parameters.end());
    }
}

bool RigEditor::can_paste_settings(SlotId slot) const
{
    return !copied_product_.empty() && rig_->descriptor_id(slot) == copied_product_;
}

void RigEditor::paste_settings(SlotId slot)
{
    if (!can_paste_settings(slot))
    {
        return;
    }
    for (const auto& [id, value] : copied_values_)
    {
        rig_->set_parameter(slot, id.c_str(), value);
    }
}

void RigEditor::set_chain_type(ChainType type)
{
    attempt(
        [&]
        {
            applier_.switch_chain_type(topology_, *rig_, type);
        });
}

void RigEditor::set_di_tap(DiTap tap)
{
    attempt(
        [&]
        {
            applier_.edit(topology_, *rig_,
                          [tap](RigTopology& edited, RigTransaction&)
                          {
                              edited.set_di_tap(tap);
                          });
        });
}

bool RigEditor::is_direct_muted() const
{
    const std::optional<ui::MixerFlags> flags = ui::direct_flags(hidden());
    return !flags.has_value() || is_switched_off(*hidden().di_strip) ||
           rig_->get_parameter(flags->bus, flags->mute_id().c_str()) >= 0.5f;
}

void RigEditor::toggle_direct_mute()
{
    const std::optional<ui::MixerFlags> flags = ui::direct_flags(hidden());
    if (!flags.has_value())
    {
        return;
    }
    const bool is_muted = is_direct_muted();
    set_switched_off(*hidden().di_strip, false);
    rig_->set_parameter(flags->bus, flags->mute_id().c_str(), is_muted ? 0.0f : 1.0f);
}

bool RigEditor::move_cabinet(std::size_t lane, std::size_t room)
{
    return attempt(
        [&]
        {
            applier_.move_cabinet(topology_, *rig_, lane, room);
        });
}

std::size_t RigEditor::room_count() const
{
    return hidden().rooms.size();
}

RigEditor::SlotId RigEditor::room_slot(std::size_t room) const
{
    return *hidden().rooms[room].room;
}

SushiDSP::Room::Arrangement RigEditor::room(std::size_t room) const
{
    return rig_->room_arrangement(room_slot(room));
}

const SushiDSP::room::RoomHost* RigEditor::room_node(std::size_t room) const
{
    return rig_->room_host(room_slot(room));
}

void RigEditor::arrange_room(std::size_t room, const SushiDSP::Room::Arrangement& arrangement)
{
    attempt(
        [&]
        {
            std::string reason = "There is no such room.";
            if (room >= room_count() ||
                !rig_->set_room_arrangement(room_slot(room), arrangement, reason))
            {
                throw std::runtime_error(reason);
            }
        });
}

std::optional<RigEditor::SlotId> RigEditor::add_microphone(std::size_t room)
{
    std::optional<SlotId> added;
    attempt(
        [&]
        {
            added = applier_.add_microphone(topology_, *rig_, room);
        });
    return added;
}

std::vector<ui::MixerGroup> RigEditor::strips() const
{
    return ui::mixer_groups(topology_, hidden());
}

bool RigEditor::is_switched_off(SlotId slot) const
{
    return rig_->is_switched_off(slot);
}

void RigEditor::set_switched_off(SlotId slot, bool switched_off)
{
    attempt(
        [&]
        {
            rig_->set_switched_off(slot, switched_off);
        });
}

float RigEditor::take_strip_peak(SlotId strip)
{
    return rig_->take_peak(strip);
}

void RigEditor::remove_microphone(SlotId microphone)
{
    attempt(
        [&]
        {
            applier_.remove_microphone(topology_, *rig_, microphone);
        });
}

void RigEditor::rewire()
{
    attempt(
        [&]
        {
            applier_.apply(topology_, *rig_);
        });
}

bool RigEditor::attempt(const std::function<void()>& edit)
{
    try
    {
        edit();
        error_.clear();
        return true;
    }
    catch (const std::exception& refusal)
    {
        error_ = refusal.what();
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY, "a rig edit was refused: {}", error_);
        return false;
    }
}

std::optional<RigEditor::SlotId> RigEditor::room_of(SlotId cabinet) const
{
    const std::optional<StageAddress> address = topology_.find(cabinet);
    if (!address.has_value() || address->kind != StageKind::Cabinet)
    {
        return std::nullopt;
    }
    const std::size_t room = topology_.cabinet_room(address->lane);
    return room < hidden().rooms.size() ? hidden().rooms[room].room : std::nullopt;
}

void RigEditor::fit_cabinet(SlotId slot, SushiDSP::room::CabinetKind kind)
{
    const std::optional<SlotId> room = room_of(slot);
    if (!room.has_value())
    {
        throw std::runtime_error("The cabinet stands in no room.");
    }
    SushiDSP::Room::Arrangement arrangement = rig_->room_arrangement(*room);
    const SushiDSP::room::CabinetGeometry& box = SushiDSP::room::cabinet_preset(kind).geometry;
    if (const SushiDSP::Room::SourcePlacement* const held = arrangement.find_source(slot))
    {
        // A box that stood on the floor, or a caster's height over it, stands on it again.
        constexpr double K_ON_THE_FLOOR_M = 0.2;
        SushiDSP::Room::Pose pose = held->pose;
        const double under = pose.position.z - 0.5 * held->cabinet.height_m;
        pose.position.z =
            0.5 * box.height_m + (std::fabs(under) <= K_ON_THE_FLOOR_M ? 0.0 : under);
        arrangement.move_source(slot, pose);
    }
    arrangement.set_source_cabinet(slot, box);
    std::string reason;
    if (!rig_->set_room_arrangement(*room, arrangement, reason))
    {
        throw std::runtime_error(reason);
    }
}

RigEditor::SlotId RigEditor::create(const std::string& product, RigTransaction& edit) const
{
    if (!find_gear(product, std::nullopt).has_value())
    {
        throw std::runtime_error("There is no gear called '" + product + "'.");
    }
    const SlotId slot = edit.add(product);
    if (gear_kind_of(product) == GearKind::Cabinet &&
        files_.exists(default_cabinet_path_))
    {
        std::string reason;
        if (!edit.set_cabinet(slot, default_cabinet_path_, reason))
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "the bundled cabinet impulse response '{}' was refused: {}; the cabinet "
                        "starts with none",
                        default_cabinet_path_, reason);
        }
    }
    return slot;
}
