/**************************************************************************/
/* rig_topology.cpp                                                       */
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
 * @file rig_topology.cpp
 * @brief Implements the rig's chain model.
 * @author Mustafa Garip & Sushi Systems
 */

#include "rig_topology.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

namespace
{
    /// @brief Holds the lanes and the slots per lane of one stage kind under one chain type.
    struct StageRule
    {
            std::size_t lanes;    ///< Holds the lanes; 0 when the type has no such stage.
            std::size_t capacity; ///< Holds the slots of each lane.
    };

    /// @brief Holds every rule: a row per ChainType, a column per StageKind.
    constexpr std::array<std::array<StageRule, K_STAGE_KIND_COUNT>, 4> K_RULES = {
        {{{{0, 0}, {0, 0}, {1, 12}, {1, 1}, {1, 4}, {2, 1}, {2, 2}, {1, 2}, {1, 6}}},
         {{{1, 6}, {1, 3}, {2, 6}, {2, 1}, {2, 4}, {2, 1}, {2, 2}, {1, 2}, {1, 6}}},
         {{{1, 6}, {1, 3}, {3, 6}, {3, 1}, {3, 4}, {3, 1}, {3, 2}, {0, 0}, {1, 6}}},
         {{{2, 6}, {0, 0}, {2, 6}, {2, 1}, {2, 4}, {2, 1}, {2, 2}, {1, 2}, {1, 6}}}}};

    /// @brief Reads one rule.
    constexpr const StageRule& rule(ChainType type, StageKind kind) noexcept
    {
        return K_RULES[static_cast<std::size_t>(type)][static_cast<std::size_t>(kind)];
    }

    /// @brief Moves the last slots of one list to the front of another.
    void shift_back(std::vector<ui::SlotId>& from, std::vector<ui::SlotId>& to, std::size_t count)
    {
        const auto first = from.end() - static_cast<std::ptrdiff_t>(count);
        to.insert(to.begin(), first, from.end());
        from.erase(first, from.end());
    }
} // namespace

std::size_t RigTopology::path_count(ChainType type) noexcept
{
    return rule(type, StageKind::Amplifier).lanes;
}

std::size_t RigTopology::lane_count(ChainType type, StageKind kind) noexcept
{
    return rule(type, kind).lanes;
}

std::size_t RigTopology::capacity(ChainType type, StageKind kind) noexcept
{
    return rule(type, kind).capacity;
}

bool RigTopology::accepts(StageKind stage, GearKind gear) noexcept
{
    switch (stage)
    {
    case StageKind::Amplifier:
        return gear == GearKind::Amplifier;
    case StageKind::Cabinet:
        return gear == GearKind::Cabinet;
    default:
        return is_effect(gear);
    }
}

std::size_t RigTopology::path_of_cabinet(ChainType type, std::size_t lane) noexcept
{
    return path_count(type) == 1 ? 0 : lane;
}

std::size_t RigTopology::position(const StageAddress& address) noexcept
{
    return static_cast<std::size_t>(address.kind) * K_MAX_LANES + address.lane;
}

ChainType RigTopology::chain_type() const noexcept
{
    return type_;
}

ChainTypeChange RigTopology::set_chain_type(ChainType type)
{
    ChainTypeChange change;
    if (type == type_)
    {
        return change;
    }

    RigTopology next = *this;
    next.type_ = type;
    std::vector<SlotId>& input = next.lists_[position({StageKind::Input, 0})];
    std::vector<SlotId>& shared = next.lists_[position({StageKind::Shared, 0})];
    std::vector<SlotId>& preamp = next.lists_[position({StageKind::Preamp, 0})];
    if (lane_count(type, StageKind::Shared) == 0)
    {
        shift_back(shared, preamp, shared.size());
    }
    if (lane_count(type, StageKind::Input) == 0)
    {
        shift_back(input, preamp, input.size());
    }
    // What the first path's own stage cannot hold steps back in front of the split.
    const std::size_t room = capacity(type, StageKind::Preamp);
    if (preamp.size() > room)
    {
        const std::size_t over = preamp.size() - room;
        if (input.size() + over > capacity(type, StageKind::Input))
        {
            throw std::runtime_error("That chain has no place for " + std::to_string(over) +
                                     " of the effects in front of the first amplifier.");
        }
        input.insert(input.end(), preamp.begin(),
                     preamp.begin() + static_cast<std::ptrdiff_t>(over));
        preamp.erase(preamp.begin(), preamp.begin() + static_cast<std::ptrdiff_t>(over));
    }

    for (std::size_t index = 0; index < K_STAGE_KIND_COUNT; ++index)
    {
        const StageKind kind = static_cast<StageKind>(index);
        // A single path's second cabinet goes with the path that a split gave it.
        const bool own_lane = kind == StageKind::Cabinet || kind == StageKind::CabinetEffects;
        const bool one_path = path_count(type) == 1;
        const bool one_before = path_count(type_) == 1;
        const std::size_t kept = own_lane && one_path ? 1u : lane_count(type, kind);
        const std::size_t before = own_lane && one_before ? 1u : lane_count(type_, kind);
        for (std::size_t lane = kept; lane < K_MAX_LANES; ++lane)
        {
            std::vector<SlotId>& slots = next.lists_[position({kind, lane})];
            // An empty stage of a closed path is reported too: the path comes back without it.
            if (!slots.empty() || (lane > 0 && lane < before))
            {
                change.closed.push_back({{kind, lane}, std::exchange(slots, {})});
            }
        }
        for (std::size_t lane = before; lane < kept; ++lane)
        {
            if (next.lists_[position({kind, lane})].empty())
            {
                change.opened.push_back({kind, lane});
            }
        }
    }
    *this = std::move(next);
    return change;
}

std::vector<StageAddress> RigTopology::stages() const
{
    std::vector<StageAddress> result;
    for (std::size_t index = 0; index < K_STAGE_KIND_COUNT; ++index)
    {
        const StageKind kind = static_cast<StageKind>(index);
        for (std::size_t lane = 0; lane < lane_count(type_, kind); ++lane)
        {
            result.push_back({kind, lane});
        }
    }
    return result;
}

const std::vector<RigTopology::SlotId>& RigTopology::stage(const StageAddress& address) const
{
    static const std::vector<SlotId> K_EMPTY;
    return is_open(address) ? lists_[position(address)] : K_EMPTY;
}

bool RigTopology::is_open(const StageAddress& address) const noexcept
{
    return address.lane < lane_count(type_, address.kind);
}

bool RigTopology::has_room(const StageAddress& address) const noexcept
{
    return is_open(address) && lists_[position(address)].size() < capacity(type_, address.kind);
}

bool RigTopology::insert(const StageAddress& address, std::size_t index, SlotId slot)
{
    if (!has_room(address))
    {
        return false;
    }
    std::vector<SlotId>& target = lists_[position(address)];
    target.insert(target.begin() + static_cast<std::ptrdiff_t>(std::min(index, target.size())),
                  slot);
    return true;
}

bool RigTopology::move(SlotId slot, const StageAddress& address, std::size_t index)
{
    const std::optional<StageAddress> current = find(slot);
    if (!current.has_value() || !(*current == address || has_room(address)))
    {
        return false;
    }
    std::vector<SlotId>& source = lists_[position(*current)];
    source.erase(std::find(source.begin(), source.end(), slot));
    return insert(address, index, slot);
}

bool RigTopology::swap(SlotId first, SlotId second)
{
    const std::optional<StageAddress> from = find(first);
    const std::optional<StageAddress> to = find(second);
    if (!from.has_value() || !to.has_value())
    {
        return false;
    }
    std::vector<SlotId>& source = lists_[position(*from)];
    std::vector<SlotId>& target = lists_[position(*to)];
    std::iter_swap(std::find(source.begin(), source.end(), first),
                   std::find(target.begin(), target.end(), second));
    return true;
}

bool RigTopology::remove(SlotId slot)
{
    const std::optional<StageAddress> address = find(slot);
    if (!address.has_value())
    {
        return false;
    }
    std::vector<SlotId>& source = lists_[position(*address)];
    source.erase(std::find(source.begin(), source.end(), slot));
    return true;
}

bool RigTopology::replace(SlotId from, SlotId to)
{
    const std::optional<StageAddress> address = find(from);
    if (!address.has_value())
    {
        return false;
    }
    std::vector<SlotId>& target = lists_[position(*address)];
    *std::find(target.begin(), target.end(), from) = to;
    return true;
}

std::optional<StageAddress> RigTopology::find(SlotId slot) const
{
    for (const StageAddress& address : stages())
    {
        const std::vector<SlotId>& slots = lists_[position(address)];
        if (std::find(slots.begin(), slots.end(), slot) != slots.end())
        {
            return address;
        }
    }
    return std::nullopt;
}

std::vector<RigTopology::SlotId> RigTopology::active_slots() const
{
    std::vector<SlotId> result;
    for (const StageAddress& address : stages())
    {
        const std::vector<SlotId>& slots = lists_[position(address)];
        result.insert(result.end(), slots.begin(), slots.end());
    }
    return result;
}

bool RigTopology::is_lane_routed(std::size_t lane) const noexcept
{
    if (lane >= lane_count(type_, StageKind::Cabinet))
    {
        return false;
    }
    const auto holds_gear = [this](std::size_t index)
    {
        return !lists_[position({StageKind::Cabinet, index})].empty() ||
               !lists_[position({StageKind::CabinetEffects, index})].empty();
    };
    if (path_count(type_) > 1 || holds_gear(lane))
    {
        return true;
    }
    return lane == 0 && !holds_gear(1);
}

DiTap RigTopology::di_tap() const noexcept
{
    return di_tap_;
}

void RigTopology::set_di_tap(DiTap tap) noexcept
{
    di_tap_ = tap;
}

bool RigTopology::has_di() const noexcept
{
    return lane_count(type_, StageKind::DirectInput) > 0;
}

std::size_t RigTopology::cabinet_room(std::size_t lane) const noexcept
{
    return lane < K_MAX_LANES ? rooms_[lane] : 0;
}

bool RigTopology::set_cabinet_room(std::size_t lane, std::size_t room) noexcept
{
    if (lane >= lane_count(type_, StageKind::Cabinet) || room > room_count() ||
        room >= K_MAX_LANES)
    {
        return false;
    }
    rooms_[lane] = room;
    return true;
}

std::size_t RigTopology::room_count() const noexcept
{
    return 1 + *std::max_element(rooms_.begin(), rooms_.end());
}

std::vector<std::size_t> RigTopology::close_empty_rooms()
{
    std::vector<std::size_t> kept;
    for (std::size_t room = 0; room < K_MAX_LANES; ++room)
    {
        bool used = false;
        for (std::size_t lane = 0; lane < lane_count(type_, StageKind::Cabinet); ++lane)
        {
            used = used || (rooms_[lane] == room &&
                            !lists_[position({StageKind::Cabinet, lane})].empty());
        }
        if (used)
        {
            kept.push_back(room);
        }
    }
    if (kept.empty())
    {
        kept.push_back(0);
    }
    for (std::size_t& room : rooms_)
    {
        const auto found = std::find(kept.begin(), kept.end(), room);
        room = found == kept.end() ? 0u : static_cast<std::size_t>(found - kept.begin());
    }
    return kept;
}

bool RigTopology::append(std::size_t lane, SlotId slot, GearKind gear)
{
    std::size_t reached = static_cast<std::size_t>(StageKind::Preamp);
    for (std::size_t index = reached; index < K_STAGE_KIND_COUNT; ++index)
    {
        const StageKind kind = static_cast<StageKind>(index);
        if (kind != StageKind::DirectInput && !stage({kind, lane}).empty())
        {
            reached = index;
        }
    }
    for (std::size_t index = reached; index < K_STAGE_KIND_COUNT; ++index)
    {
        const StageAddress address{static_cast<StageKind>(index), lane};
        if (address.kind != StageKind::DirectInput && accepts(address.kind, gear) &&
            has_room(address))
        {
            return insert(address, stage(address).size(), slot);
        }
    }
    return false;
}

RigTopology RigTopology::from_linear_order(const std::vector<std::pair<SlotId, GearKind>>& order)
{
    RigTopology topology;
    for (const auto& [slot, gear] : order)
    {
        if (!topology.append(0, slot, gear))
        {
            throw std::runtime_error("The preset's chain does not fit a single path.");
        }
    }
    return topology;
}
