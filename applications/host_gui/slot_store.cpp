/**************************************************************************/
/* slot_store.cpp                                                         */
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
 * @file slot_store.cpp
 * @brief Implements the edits on a rig's slots and edges.
 * @author Mustafa Garip & Sushi Systems
 */

#include "slot_store.hpp"

#include <algorithm>
#include <set>
#include <utility>

SlotStore::SlotId SlotStore::add(const std::string& descriptor_id,
                                 std::map<std::string, float> parameters)
{
    const SlotId id = next_id_++;
    Slot slot;
    slot.descriptor_id = descriptor_id;
    slot.parameters = std::move(parameters);
    slots_[id] = std::move(slot);
    order_.push_back(id);
    return id;
}

SlotStore::Slot* SlotStore::find(SlotId slot)
{
    const auto it = slots_.find(slot);
    return it != slots_.end() ? &it->second : nullptr;
}

const SlotStore::Slot* SlotStore::find(SlotId slot) const
{
    const auto it = slots_.find(slot);
    return it != slots_.end() ? &it->second : nullptr;
}

const std::vector<SlotStore::SlotId>& SlotStore::order() const noexcept
{
    return order_;
}

const std::vector<SlotStore::Edge>& SlotStore::edges() const noexcept
{
    return edges_;
}

void SlotStore::connect(const Edge& edge)
{
    const bool present = std::any_of(edges_.begin(), edges_.end(),
                                     [&edge](const Edge& held)
                                     {
                                         return held.from == edge.from && held.to == edge.to &&
                                                held.from_port == edge.from_port &&
                                                held.to_port == edge.to_port;
                                     });
    if (!present)
    {
        edges_.push_back(edge);
    }
}

void SlotStore::disconnect(SlotId from, SlotId to)
{
    edges_.erase(std::remove_if(edges_.begin(), edges_.end(),
                                [from, to](const Edge& edge)
                                {
                                    return edge.from == from && edge.to == to;
                                }),
                 edges_.end());
}

void SlotStore::clear_edges()
{
    edges_.clear();
}

void SlotStore::detach(SlotId slot)
{
    // The neighbors are found before the edges are erased; see applications/host_gui/README.md.
    std::optional<Edge> upstream;
    std::optional<Edge> downstream;
    for (const Edge& edge : edges_)
    {
        if (edge.to == slot)
        {
            upstream = edge;
        }
        if (edge.from == slot)
        {
            downstream = edge;
        }
    }

    edges_.erase(std::remove_if(edges_.begin(), edges_.end(),
                                [slot](const Edge& edge)
                                {
                                    return edge.from == slot || edge.to == slot;
                                }),
                 edges_.end());

    if (upstream.has_value() && downstream.has_value())
    {
        connect({upstream->from, downstream->to, upstream->from_port, downstream->to_port});
    }
}

void SlotStore::remove(SlotId slot)
{
    detach(slot);
    slots_.erase(slot);
    order_.erase(std::remove(order_.begin(), order_.end(), slot), order_.end());
}

void SlotStore::chain_last(SlotId slot)
{
    const auto place = std::find(order_.begin(), order_.end(), slot);
    if (place != order_.end() && place != order_.begin())
    {
        connect({*std::prev(place), slot, 0, 0});
    }
}

void SlotStore::move_before(SlotId moved, std::optional<SlotId> following)
{
    if (following.has_value() && *following == moved)
    {
        return;
    }
    detach(moved);
    order_.erase(std::remove(order_.begin(), order_.end(), moved), order_.end());
    if (following.has_value())
    {
        // The edge that pointed at the following slot now feeds the moved one.
        for (Edge& edge : edges_)
        {
            if (edge.to == *following)
            {
                edge.to = moved;
            }
        }
        connect({moved, *following, 0, 0});
        order_.insert(std::find(order_.begin(), order_.end(), *following), moved);
        return;
    }
    if (!order_.empty())
    {
        connect({moved, order_.front(), 0, 0});
    }
    order_.insert(order_.begin(), moved);
}

void SlotStore::order_before(SlotId moved, SlotId following)
{
    order_.erase(std::remove(order_.begin(), order_.end(), moved), order_.end());
    order_.insert(std::find(order_.begin(), order_.end(), following), moved);
}

std::vector<SlotStore::SlotId> SlotStore::upstream_of(SlotId slot) const
{
    std::vector<SlotId> result;
    for (const Edge& edge : edges_)
    {
        if (edge.to == slot)
        {
            result.push_back(edge.from);
        }
    }
    return result;
}

std::vector<SlotStore::SlotId> SlotStore::downstream_of(SlotId slot) const
{
    std::vector<SlotId> result;
    for (const Edge& edge : edges_)
    {
        if (edge.from == slot)
        {
            result.push_back(edge.to);
        }
    }
    return result;
}

SlotStore::BranchEnd SlotStore::branch_end(SlotId start) const
{
    SlotId current = start;
    std::set<SlotId> visited;
    while (visited.insert(current).second)
    {
        if (upstream_of(current).size() >= 2)
        {
            return {current, true};
        }
        const std::vector<SlotId> next = downstream_of(current);
        if (next.size() != 1)
        {
            return {current, false};
        }
        current = next.front();
    }
    // A cycle walked back onto a slot already left behind; stop rather than circle it forever.
    return {current, false};
}

void SlotStore::clear()
{
    slots_.clear();
    edges_.clear();
    order_.clear();
    next_id_ = 0;
}
