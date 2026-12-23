/**************************************************************************/
/* test_chain.cpp                                                         */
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
 * @file test_chain.cpp
 * @brief Tests how RigController edits its chain, its branches, its parameters and its edges.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "rig_controller.hpp"
#include "applications/host_gui/rig_products.hpp"
#include "applications/host_gui/rig_steps.hpp"
#include <SushiDSP/nodes/tubedreamer/tube_dreamer.hpp>
#include <SushiDSP/session/rig_preset/node_catalogue.hpp>

namespace
{
    /// @brief Holds the rigs the chain tests build, on the catalogue of the fixture.
    class Small_RigControllerChain : public TestSupport::RigProducts
    {
    };

    /// @brief Runs the rig's published graph over one block of silence.
    /// @param controller The rig to run.
    /// @param frames The block length, at most the rig's prepared block size.
    void process_silent_block(RigController& controller, std::uint32_t frames)
    {
        std::vector<float> in(frames, 0.0f);
        std::vector<float> out(frames, 0.0f);
        const float* ins[1] = {in.data()};
        float* outs[1] = {out.data()};
        SushiDSP::ProcessContext context{outs, ins, frames, 0.0};
        controller.active_graph()->process(context);
    }

    /// @brief Runs one block through the rig's active graph.
    /// @param controller The rig to run.
    /// @param in The block, at most the rig's prepared block size.
    /// @return The block the graph wrote.
    std::vector<float> process_block(RigController& controller, const std::vector<float>& in)
    {
        std::vector<float> out(in.size(), 0.0f);
        const float* ins[1] = {in.data()};
        float* outs[1] = {out.data()};
        SushiDSP::ProcessContext context{outs, ins, static_cast<std::uint32_t>(in.size()), 0.0};
        controller.active_graph()->process(context);
        return out;
    }

    /// @brief Builds a repeatable test signal: a 0.4 sine at 220 Hz sampled at 48 kHz.
    std::vector<float> make_test_signal(std::size_t frames)
    {
        std::vector<float> signal(frames, 0.0f);
        for (std::size_t frame = 0; frame < frames; ++frame)
        {
            const double phase =
                2.0 * 3.14159265358979323846 * 220.0 * static_cast<double>(frame) / 48000.0;
            signal[frame] = 0.4f * static_cast<float>(std::sin(phase));
        }
        return signal;
    }
} // namespace

TEST_F(Small_RigControllerChain, RemoveDropsFromChainAndReconnectsSurvivors)
{
    RigController controller = rig({48000.0, 256, 1});
    const RigController::SlotId a = TestSupport::append_slot(controller, "sushidsp.tubedreamer");
    const RigController::SlotId b = TestSupport::append_slot(controller, "sushidsp.jmc80");
    const RigController::SlotId c = TestSupport::append_slot(controller, "sushidsp.tubedreamer");

    controller.remove(b);

    EXPECT_EQ(controller.slot_order(), (std::vector<RigController::SlotId>{a, c}));
    EXPECT_EQ(controller.upstream_of(c), std::vector<RigController::SlotId>{a});
    ASSERT_NE(controller.active_graph(), nullptr);
    EXPECT_EQ(controller.active_graph()->nodes().size(), 2u);
}

// The splitters copy and the mixer sums at gain 1 each, so the sink holds exactly 2x.
TEST_F(Small_RigControllerChain, BatchedEditsBuildASplitterTwoBranchMixerShapeThatDoublesABlock)
{
    RigController controller = rig({48000.0, 256, 1});
    const RigController::SlotId source = controller.add_node("sushidsp.splitter", false);
    const RigController::SlotId splitter = controller.add_node("sushidsp.splitter", false);
    const RigController::SlotId branch_a = controller.add_node("sushidsp.splitter", false);
    const RigController::SlotId branch_b = controller.add_node("sushidsp.splitter", false);
    const RigController::SlotId mixer = controller.add_node("sushidsp.mixer", false);
    controller.connect(source, splitter, false);
    controller.connect(splitter, branch_a, false);
    controller.connect(splitter, branch_b, false);
    controller.connect(branch_a, mixer, false);
    controller.connect(branch_b, mixer, false);
    controller.publish();
    ASSERT_NE(controller.active_graph(), nullptr);
    ASSERT_EQ(controller.active_graph()->nodes().size(), 5u);
    const std::vector<float> in = make_test_signal(256);

    const std::vector<float> out = process_block(controller, in);

    std::vector<float> doubled(in.size());
    std::transform(in.begin(), in.end(), doubled.begin(),
                   [](float sample)
                   {
                       return 2.0f * sample;
                   });
    EXPECT_EQ(out, doubled);
}

TEST_F(Small_RigControllerChain, AProductNobodyListsKeepsItsSlotAndGetsNoNode)
{
    RigController controller = rig({48000.0, 256, 1});
    const RigController::SlotId a = TestSupport::append_slot(controller, "sushidsp.tubedreamer");
    const RigController::SlotId unknown =
        TestSupport::append_slot(controller, "sushidsp.does_not_exist");
    const RigController::SlotId b = TestSupport::append_slot(controller, "sushidsp.jmc80");

    // The slot keeps its place and its descriptor id; only the graph leaves it out.
    EXPECT_EQ(controller.slot_order(), (std::vector<RigController::SlotId>{a, unknown, b}));
    EXPECT_EQ(controller.descriptor_id(unknown), "sushidsp.does_not_exist");
    ASSERT_NE(controller.active_graph(), nullptr);
    SushiDSP::RigGraph& graph = *controller.active_graph();
    ASSERT_EQ(graph.nodes().size(), 2u);

    // The block passes through: the node after the unknown slot is fed by the one before it.
    std::size_t fed_nodes = 0;
    for (SushiDSP::NodeHandle handle : graph.nodes())
    {
        fed_nodes += graph.upstream_of(handle).size();
    }
    EXPECT_EQ(fed_nodes, 1u);
}

TEST_F(Small_RigControllerChain, AProductTheInjectedCatalogueDoesNotListGetsNoNode)
{
    SushiDSP::InMemoryNodeCatalogue only_the_dreamer;
    only_the_dreamer.add(SushiDSP::tube_dreamer_descriptor());
    RigController controller({48000.0, 256, 1}, RigController::ClockSource{}, only_the_dreamer);
    TestSupport::append_slot(controller, "sushidsp.tubedreamer");

    TestSupport::append_slot(controller, "sushidsp.jmc80");

    ASSERT_NE(controller.active_graph(), nullptr);
    EXPECT_EQ(controller.active_graph()->nodes().size(), 1u);
}

TEST_F(Small_RigControllerChain, ParameterValuesSurviveARewiring)
{
    RigController controller = rig({48000.0, 256, 1});
    const RigController::SlotId amp = TestSupport::append_slot(controller, "sushidsp.jmc80");
    const RigController::SlotId ts = TestSupport::append_slot(controller, "sushidsp.tubedreamer");
    controller.set_parameter(ts, "drive", 0.42f);

    controller.clear_edges(false);
    controller.connect(ts, amp);

    EXPECT_EQ(controller.get_parameter(ts, "drive"), 0.42f);
}

TEST_F(Small_RigControllerChain, GetParameterReturnsTheDescriptorDefaultBeforeAnySet)
{
    RigController controller = rig({48000.0, 256, 1});
    const RigController::SlotId ts = TestSupport::append_slot(controller, "sushidsp.tubedreamer");

    EXPECT_EQ(controller.get_parameter(ts, "drive"), default_of("sushidsp.tubedreamer", "drive"));
}

TEST_F(Small_RigControllerChain, SetParameterLeavesTheNodeAtItsDefaultBeforeProcess)
{
    RigController controller = rig({48000.0, 64, 1});
    const RigController::SlotId ts = TestSupport::append_slot(controller, "sushidsp.tubedreamer");

    controller.set_parameter(ts, "tone", 0.9f);

    SushiDSP::AudioNode* node =
        controller.active_graph()->node(controller.active_graph()->nodes().front());
    ASSERT_NE(node, nullptr);
    EXPECT_EQ(node->get_parameter("tone"), default_of("sushidsp.tubedreamer", "tone"));
}

TEST_F(Small_RigControllerChain, SetParameterReachesTheNodeAfterProcess)
{
    RigController controller = rig({48000.0, 64, 1});
    const RigController::SlotId ts = TestSupport::append_slot(controller, "sushidsp.tubedreamer");
    controller.set_parameter(ts, "tone", 0.9f);

    process_silent_block(controller, 64);

    SushiDSP::AudioNode* node =
        controller.active_graph()->node(controller.active_graph()->nodes().front());
    ASSERT_NE(node, nullptr);
    EXPECT_EQ(node->get_parameter("tone"), 0.9f);
    EXPECT_EQ(controller.dropped_parameter_changes(), 0u);
}

TEST_F(Small_RigControllerChain, SetParameterIsMirroredByGetParameterImmediately)
{
    RigController controller = rig({48000.0, 64, 1});
    const RigController::SlotId ts = TestSupport::append_slot(controller, "sushidsp.tubedreamer");

    controller.set_parameter(ts, "tone", 0.9f);

    EXPECT_EQ(controller.get_parameter(ts, "tone"), 0.9f);
}

TEST_F(Small_RigControllerChain, RebuildSeedsFreshNodesWithStoredParameters)
{
    RigController controller = rig({48000.0, 64, 1});
    const RigController::SlotId ts = TestSupport::append_slot(controller, "sushidsp.tubedreamer");
    controller.set_parameter(ts, "tone", 0.9f);

    TestSupport::append_slot(controller, "sushidsp.jmc80");

    SushiDSP::AudioNode* node =
        controller.active_graph()->node(controller.active_graph()->nodes().front());
    ASSERT_NE(node, nullptr);
    EXPECT_EQ(node->get_parameter("tone"), 0.9f);
}

TEST_F(Small_RigControllerChain, EdgesListsStoredEdgesInOrder)
{
    RigController controller = rig({48000.0, 64, 1});
    const RigController::SlotId a = TestSupport::append_slot(controller, "sushidsp.tubedreamer");
    const RigController::SlotId b = TestSupport::append_slot(controller, "sushidsp.jmc80");
    const RigController::SlotId c = TestSupport::append_slot(controller, "sushidsp.tubedreamer");

    using Edge = std::pair<RigController::SlotId, RigController::SlotId>;
    EXPECT_EQ(controller.edges(), (std::vector<Edge>{{a, b}, {b, c}}));
}

TEST_F(Small_RigControllerChain, ClearEdgesLeavesSlotsLive)
{
    RigController controller = rig({48000.0, 64, 1});
    TestSupport::append_slot(controller, "sushidsp.tubedreamer");
    TestSupport::append_slot(controller, "sushidsp.jmc80");
    ASSERT_EQ(controller.edges().size(), 1u);

    controller.clear_edges(false);

    EXPECT_TRUE(controller.edges().empty());
    EXPECT_EQ(controller.slot_order().size(), 2u);
}
