/**************************************************************************/
/* chain_editor.cpp                                                       */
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
 * @file chain_editor.cpp
 * @brief Implements the edits of the gear in the chain that is open.
 * @author Mustafa Garip & Sushi Systems
 */

#include "chain_editor.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_node.hpp>
#include <SushiDSP/nodes/jmc80/jmc80.hpp>
#include <SushiDSP/nodes/tubedreamer/tube_dreamer.hpp>

#include "gear_kind.hpp"
#include "ui/mixer_model.hpp"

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
            StageAddress address;                     ///< Holds the stage.
            std::size_t index = 0;                    ///< Holds the place in it.
            std::optional<OpenRig::SlotId> exchanged; ///< Holds the slot it takes over.
    };

    /// @brief Chooses the place a double click on a product means.
    std::optional<Target> target_of(const RigTopology& topology, GearKind kind,
                                    std::optional<OpenRig::SlotId> selected)
    {
        const std::optional<StageAddress> current =
            selected.has_value() ? topology.find(*selected) : std::nullopt;
        if (current.has_value() && RigTopology::accepts(current->kind, kind))
        {
            const std::vector<OpenRig::SlotId>& slots = topology.stage(*current);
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
            if (address.kind == StageKind::DirectInput || !RigTopology::accepts(address.kind, kind))
            {
                continue;
            }
            const std::vector<OpenRig::SlotId>& slots = topology.stage(address);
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

ChainEditor::ChainEditor(OpenRig& rig, CabinetFitter& cabinets) : open_(rig), cabinets_(cabinets)
{
}

void ChainEditor::place_starter_gear()
{
    if (!open_.topology().active_slots().empty())
    {
        return;
    }
    open_.attempt(
        [&]
        {
            open_.edit(
                [&](RigTopology& edited, RigTransaction& edit)
                {
                    for (const char* id : starter_gear())
                    {
                        const SlotId slot = create(id, std::nullopt, edit);
                        edited.append(0, slot, gear_kind_of(id));
                    }
                });
            open_.rig().set_bypassed(open_.topology().stage({StageKind::Preamp, 0}).front(), true);
            selected_ = open_.topology().stage({StageKind::Amplifier, 0}).front();
        });
}

const RigTopology& ChainEditor::topology() const noexcept
{
    return open_.topology();
}

const std::string& ChainEditor::error() const noexcept
{
    return open_.error();
}

void ChainEditor::clear_error() noexcept
{
    open_.set_error("");
}

std::optional<ChainEditor::SlotId> ChainEditor::selected() const
{
    if (selected_.has_value() && open_.topology().find(*selected_).has_value())
    {
        return selected_;
    }
    for (const StageAddress& address : open_.topology().stages())
    {
        if (address.kind == StageKind::Amplifier && !open_.topology().stage(address).empty())
        {
            return open_.topology().stage(address).front();
        }
    }
    const std::vector<SlotId> slots = open_.topology().active_slots();
    return slots.empty() ? std::nullopt : std::optional<SlotId>(slots.front());
}

void ChainEditor::select(std::optional<SlotId> slot) noexcept
{
    selected_ = slot;
}

std::optional<std::size_t> ChainEditor::gear_of(SlotId slot) const
{
    return find_gear(open_.rig().descriptor_id(slot), cabinets_.stock_in(slot));
}

void ChainEditor::place(const GearItem& gear, const StageAddress& address, std::size_t index)
{
    open_.attempt(
        [&]
        {
            SlotId placed = 0;
            std::optional<SlotId> brought;
            open_.edit(
                [&](RigTopology& edited, RigTransaction& edit)
                {
                    placed = create(gear.product, gear.cabinet, edit);
                    if (!RigTopology::accepts(address.kind, gear.kind) ||
                        !edited.insert(address, index, placed))
                    {
                        throw std::runtime_error("That place is taken.");
                    }
                    brought = cabinets_.fill_path(gear.product, placed, edited, edit);
                });
            settle(gear, placed, brought);
        });
}

void ChainEditor::add(const GearItem& gear)
{
    const std::optional<Target> target = target_of(open_.topology(), gear.kind, selected());
    if (!target.has_value())
    {
        open_.set_error("This chain has no place for that gear.");
        return;
    }
    if (target->exchanged.has_value())
    {
        exchange(*target->exchanged, gear);
        return;
    }
    place(gear, target->address, target->index);
}

void ChainEditor::exchange(SlotId slot, const GearItem& gear)
{
    open_.attempt(
        [&]
        {
            const std::string current = open_.rig().descriptor_id(slot);
            if (!is_exchangeable(gear.kind, gear_kind_of(current)))
            {
                throw std::runtime_error("That place takes another kind of gear.");
            }
            SlotId placed = slot;
            std::optional<SlotId> brought;
            const bool stays = gear.product == current && gear.cabinet.has_value();
            if (!stays)
            {
                open_.edit(
                    [&](RigTopology& edited, RigTransaction& edit)
                    {
                        placed = create(gear.product, gear.cabinet, edit);
                        edited.replace(slot, placed);
                        brought = cabinets_.fill_path(gear.product, placed, edited, edit);
                    });
            }
            settle(gear, placed, brought);
        });
}

void ChainEditor::step_gear(SlotId slot, int step)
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

void ChainEditor::move(SlotId slot, const StageAddress& address, std::size_t index)
{
    const std::vector<SlotId>& slots = open_.topology().stage(address);
    const auto held = std::find(slots.begin(), slots.end(), slot);
    const bool from_before =
        held != slots.end() && static_cast<std::size_t>(held - slots.begin()) < index;
    const std::size_t landing = from_before ? index - 1 : index;
    if (held != slots.end() && static_cast<std::size_t>(held - slots.begin()) == landing)
    {
        return;
    }
    const bool moved = open_.attempt(
        [&]
        {
            open_.edit(
                [&](RigTopology& edited, RigTransaction&)
                {
                    const GearKind kind = gear_kind_of(open_.rig().descriptor_id(slot));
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

void ChainEditor::swap(SlotId first, SlotId second)
{
    if (first == second)
    {
        return;
    }
    const bool swapped = open_.attempt(
        [&]
        {
            if (!is_exchangeable(gear_kind_of(open_.rig().descriptor_id(first)),
                                 gear_kind_of(open_.rig().descriptor_id(second))))
            {
                throw std::runtime_error("That place takes another kind of gear.");
            }
            open_.edit(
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

void ChainEditor::remove(SlotId slot)
{
    open_.attempt(
        [&]
        {
            open_.edit(
                [slot](RigTopology& edited, RigTransaction&)
                {
                    edited.remove(slot);
                });
        });
}

void ChainEditor::toggle_bypass(SlotId slot)
{
    open_.attempt(
        [&]
        {
            open_.rig().set_bypassed(slot, !open_.rig().is_bypassed(slot));
        });
}

void ChainEditor::copy_settings(SlotId slot)
{
    if (const std::optional<RigController::SlotSnapshot> saved = open_.rig().snapshot(slot))
    {
        copied_product_ = saved->descriptor_id;
        copied_values_.clear();
        copied_values_.insert(saved->parameters.begin(), saved->parameters.end());
    }
}

bool ChainEditor::can_paste_settings(SlotId slot) const
{
    return !copied_product_.empty() && open_.rig().descriptor_id(slot) == copied_product_;
}

void ChainEditor::paste_settings(SlotId slot)
{
    if (!can_paste_settings(slot))
    {
        return;
    }
    for (const auto& [id, value] : copied_values_)
    {
        open_.rig().set_parameter(slot, id.c_str(), value);
    }
}

void ChainEditor::set_chain_type(ChainType type)
{
    open_.attempt(
        [&]
        {
            open_.switch_chain_type(type);
        });
}

void ChainEditor::set_di_tap(DiTap tap)
{
    open_.attempt(
        [&]
        {
            open_.edit(
                [tap](RigTopology& edited, RigTransaction&)
                {
                    edited.set_di_tap(tap);
                });
        });
}

bool ChainEditor::is_direct_muted() const
{
    const std::optional<ui::MixerFlags> flags = ui::direct_flags(open_.hidden());
    return !flags.has_value() || open_.rig().is_switched_off(*open_.hidden().di_strip) ||
           open_.rig().get_parameter(flags->bus, flags->mute_id().c_str()) >= 0.5f;
}

void ChainEditor::toggle_direct_mute()
{
    const std::optional<ui::MixerFlags> flags = ui::direct_flags(open_.hidden());
    if (!flags.has_value())
    {
        return;
    }
    const bool is_muted = is_direct_muted();
    open_.attempt(
        [&]
        {
            open_.rig().set_switched_off(*open_.hidden().di_strip, false);
        });
    open_.rig().set_parameter(flags->bus, flags->mute_id().c_str(), is_muted ? 0.0f : 1.0f);
}

ChainEditor::SlotId ChainEditor::create(const std::string& product,
                                        std::optional<StockCabinet> cabinet,
                                        RigTransaction& edit) const
{
    if (!find_gear(product, std::nullopt).has_value())
    {
        throw std::runtime_error("There is no gear called '" + product + "'.");
    }
    return gear_kind_of(product) == GearKind::Cabinet
               ? cabinets_.create(cabinet.value_or(StockCabinet::FourByTwelve), edit)
               : edit.add(product);
}

void ChainEditor::settle(const GearItem& gear, SlotId placed, std::optional<SlotId> brought)
{
    selected_ = placed;
    if (gear.cabinet.has_value())
    {
        cabinets_.fit(placed, *gear.cabinet);
        return;
    }
    cabinets_.follow(gear.product, placed, brought);
}
