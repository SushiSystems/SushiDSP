/**************************************************************************/
/* node_edges.cpp                                                         */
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
 * @file node_edges.cpp
 * @brief Implements the way from slots and their edges to nodes and theirs.
 * @author Mustafa Garip & Sushi Systems
 */

#include "node_edges.hpp"

#include <tuple>

#include "effects_loop_ports.hpp"

namespace
{
    /// @brief Reports whether a node has neighbours on one side and every one of them rests.
    /// @param idle The nodes known to rest.
    /// @param near_end The end of an edge the node is at: &NodeEdge::to asks about its feeders.
    /// @param far_end The other end.
    bool has_only_idle_neighbours(const NodeKey& node, const std::vector<NodeEdge>& edges,
                                  const std::set<NodeKey>& idle, NodeKey NodeEdge::*near_end,
                                  NodeKey NodeEdge::*far_end)
    {
        bool has_neighbour = false;
        for (const NodeEdge& edge : edges)
        {
            if (edge.*near_end == node)
            {
                has_neighbour = true;
                if (idle.count(edge.*far_end) == 0)
                {
                    return false;
                }
            }
        }
        return has_neighbour;
    }
} // namespace

std::set<SlotStore::SlotId> slots_with_loop(const SlotStore& store)
{
    std::set<SlotStore::SlotId> result;
    for (const SlotStore::Edge& edge : store.edges())
    {
        if (edge.to_port == K_LOOP_RETURN_PORT)
        {
            result.insert(edge.to);
        }
    }
    return result;
}

std::vector<NodeEdge> node_edges(const SlotStore& store,
                                 const std::set<SlotStore::SlotId>& looped)
{
    std::vector<NodeEdge> result;
    result.reserve(store.edges().size());
    for (const SlotStore::Edge& edge : store.edges())
    {
        const bool has_loop = looped.count(edge.from) != 0;
        const bool is_send = has_loop && edge.from_port == K_LOOP_SEND_PORT;
        result.push_back({{edge.from, has_loop && !is_send},
                          {edge.to, edge.to_port == K_LOOP_RETURN_PORT},
                          is_send ? 0u : edge.from_port});
    }
    return result;
}

std::set<NodeKey> idle_nodes(const SlotStore& store, const std::set<SlotStore::SlotId>& looped,
                             const std::vector<NodeEdge>& edges)
{
    std::set<NodeKey> running;
    std::set<NodeKey> idle;
    for (const SlotStore::SlotId slot : store.order())
    {
        std::set<NodeKey>& nodes = store.find(slot)->switched_off ? idle : running;
        nodes.insert({slot, false});
        if (looped.count(slot) != 0)
        {
            nodes.insert({slot, true});
        }
    }

    // Rest spreads only from an off slot, so nodes wired into a ring stay for compile() to refuse.
    bool has_spread = !idle.empty();
    while (has_spread)
    {
        has_spread = false;
        for (auto node = running.begin(); node != running.end();)
        {
            if (has_only_idle_neighbours(*node, edges, idle, &NodeEdge::to, &NodeEdge::from) ||
                has_only_idle_neighbours(*node, edges, idle, &NodeEdge::from, &NodeEdge::to))
            {
                idle.insert(*node);
                node = running.erase(node);
                has_spread = true;
            }
            else
            {
                ++node;
            }
        }
    }
    return idle;
}

std::vector<NodeEdge> bridged_edges(const std::vector<NodeEdge>& edges,
                                    const std::map<NodeKey, SushiDSP::NodeHandle>& live)
{
    std::vector<NodeEdge> result;
    std::set<std::tuple<NodeKey, NodeKey, std::uint32_t>> seen;

    for (const NodeEdge& edge : edges)
    {
        if (live.count(edge.from) == 0)
        {
            continue;
        }

        // Walk forward from edge.to through missing nodes until every live target is found.
        std::vector<NodeKey> frontier{edge.to};
        std::set<NodeKey> visited;
        while (!frontier.empty())
        {
            const NodeKey current = frontier.back();
            frontier.pop_back();
            if (!visited.insert(current).second)
            {
                continue;
            }
            if (live.count(current) != 0)
            {
                if (seen.insert({edge.from, current, edge.from_port}).second)
                {
                    result.push_back({edge.from, current, edge.from_port});
                }
                continue;
            }
            for (const NodeEdge& next : edges)
            {
                if (next.from == current)
                {
                    frontier.push_back(next.to);
                }
            }
        }
    }
    return result;
}
