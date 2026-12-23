/**************************************************************************/
/* rig_graph_builder.cpp                                                  */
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
 * @file rig_graph_builder.cpp
 * @brief Implements the way from slots and edges to a compiled graph.
 * @author Mustafa Garip & Sushi Systems
 */

#include "rig_graph_builder.hpp"

#include <cstddef>
#include <stdexcept>
#include <tuple>

#include <SushiDSP/foundation/core/looped_amplifier.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "effects_loop_ports.hpp"

RigGraphBuilder::RigGraphBuilder(const SushiDSP::PrepareInfo& info,
                                 const SushiDSP::NodeCatalogue& catalogue)
    : info_(info), catalogue_(catalogue)
{

}

std::unique_ptr<SushiDSP::RigGraph>
RigGraphBuilder::build(const SlotStore& store, bool apply_bypass, NodesBySlot& nodes_out) const
{
    nodes_out.clear();

    const std::set<SlotId> looped = slots_with_loop(store);
    auto graph = std::make_unique<SushiDSP::RigGraph>(
        info_.max_block, static_cast<std::uint32_t>(store.order().size() + looped.size() + 1));

    std::map<NodeKey, SushiDSP::NodeHandle> live;
    for (SlotId id : store.order())
    {
        const SlotStore::Slot& slot = *store.find(id);
        if (apply_bypass && slot.bypassed)
        {
            continue;
        }
        const std::optional<SlotNodes> nodes = add_nodes(*graph, slot, looped.count(id) != 0);
        if (!nodes.has_value())
        {
            continue;
        }
        nodes_out[id] = *nodes;
        live[{id, false}] = nodes->main;
        if (nodes->power_amp.has_value())
        {
            live[{id, true}] = *nodes->power_amp;
        }
    }

    // A slot with no node is bridged in either mode, as the bypassed ones are.
    const std::vector<NodeEdge> resolved = bridged_edges(node_edges(store, looped), live);

    // Fan-out is counted per output port, as RigGraph::connect() counts it.
    std::map<std::pair<NodeKey, std::uint32_t>, std::size_t> fan_out;
    std::map<NodeKey, std::size_t> fan_in;
    for (const NodeEdge& edge : resolved)
    {
        if (++fan_out[{edge.from, edge.from_port}] > SushiDSP::RigGraph::K_MAX_FAN_IN_OUT ||
            ++fan_in[edge.to] > SushiDSP::RigGraph::K_MAX_FAN_IN_OUT)
        {
            throw std::runtime_error(
                apply_bypass
                    ? "RigController::build_graph: bridging a bypassed slot would exceed the "
                      "graph's fan-in/fan-out limit"
                    : "RigController::build_graph: the rig's own edges exceed the graph's "
                      "fan-in/fan-out limit");
        }
    }

    for (const NodeEdge& edge : resolved)
    {
        graph->connect(live.at(edge.from), live.at(edge.to), edge.from_port);
    }

    // A node nothing feeds is a root; it reads the host input channel its slot names.
    for (const auto& [key, handle] : live)
    {
        if (fan_in.count(key) == 0)
        {
            graph->bind_input(handle, store.find(key.first)->input_channel);
        }
    }

    graph->compile(info_);
    return graph;
}

std::optional<SlotNodes> RigGraphBuilder::add_nodes(SushiDSP::RigGraph& graph,
                                                    const SlotStore::Slot& slot, bool looped) const
{
    const SushiDSP::NodeDescriptor* descriptor = catalogue_.find(slot.descriptor_id.c_str());
    std::unique_ptr<SushiDSP::AudioNode> node =
        descriptor != nullptr ? descriptor->make(info_) : nullptr;
    if (node == nullptr)
    {
        return std::nullopt;
    }

    // A product with no loop of its own keeps its one node, and the loop's effects follow it.
    auto* preamp = looped ? dynamic_cast<SushiDSP::LoopedAmplifier*>(node.get()) : nullptr;
    std::unique_ptr<SushiDSP::AudioNode> second =
        preamp != nullptr ? descriptor->make(info_) : nullptr;
    auto* power_amp = dynamic_cast<SushiDSP::LoopedAmplifier*>(second.get());
    SlotNodes nodes;
    if (power_amp != nullptr)
    {
        preamp->set_section(SushiDSP::AmplifierSection::Preamp);
        power_amp->set_section(SushiDSP::AmplifierSection::PowerAmp);
        nodes.power_amp = graph.add_node(std::move(second));
    }
    nodes.main = graph.add_node(std::move(node));
    return nodes;
}

std::set<RigGraphBuilder::SlotId> RigGraphBuilder::slots_with_loop(const SlotStore& store)
{
    std::set<SlotId> result;
    for (const SlotStore::Edge& edge : store.edges())
    {
        if (edge.to_port == K_LOOP_RETURN_PORT)
        {
            result.insert(edge.to);
        }
    }
    return result;
}

std::vector<RigGraphBuilder::NodeEdge> RigGraphBuilder::node_edges(const SlotStore& store,
                                                                   const std::set<SlotId>& looped)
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

std::vector<RigGraphBuilder::NodeEdge>
RigGraphBuilder::bridged_edges(const std::vector<NodeEdge>& edges,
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
