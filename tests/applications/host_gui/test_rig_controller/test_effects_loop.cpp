/**************************************************************************/
/* test_effects_loop.cpp                                                  */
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
 * @file test_effects_loop.cpp
 * @brief Tests how a rig runs an amplifier whose effects loop is in use.
 * @author Mustafa Garip & Sushi Systems
 */

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "applications/host_gui/rig_products.hpp"
#include "applications/host_gui/rig_steps.hpp"
#include "effects_loop_ports.hpp"
#include "rig_controller.hpp"

namespace
{
    using Handles = std::vector<SushiDSP::NodeHandle>;
    using SlotId = RigController::SlotId;

    constexpr const char* K_AMPLIFIER = "sushidsp.jmc80";
    constexpr const char* K_PEDAL = "sushidsp.tubedreamer";
    constexpr const char* K_DELAY = "sushidsp.dt3";
    constexpr const char* K_STRIP = "sushidsp.channel_strip";
    constexpr std::uint32_t K_BLOCK = 64;

    /// @brief Holds a rig of one amplifier, a delay in its loop and a strip after it.
    class Small_EffectsLoop : public TestSupport::RigProducts
    {
        protected:
            /// @brief Wires the rig around a product and publishes it.
            void build(const char* product)
            {
                amplifier = controller.add_node(product, false);
                effect = controller.add_node(K_DELAY, false);
                strip = controller.add_node(K_STRIP, false);
                controller.connect(amplifier, effect, false, K_LOOP_SEND_PORT);
                controller.connect(effect, amplifier, false, 0, K_LOOP_RETURN_PORT);
                controller.connect(amplifier, strip, false);
                controller.publish();
            }

            /// @brief Lists the nodes that feed one of a slot's nodes in the published graph.
            Handles feeders_of(SlotId slot, std::size_t node = 0)
            {
                return controller.active_graph()->upstream_of(controller.nodes_of(slot).at(node));
            }

            /// @brief Runs one silent block, which applies the queued parameter changes.
            void run_one_block()
            {
                std::array<float, K_BLOCK> silence{};
                std::array<float, K_BLOCK> rendered{};
                const float* inputs[1] = {silence.data()};
                float* outputs[1] = {rendered.data()};
                SushiDSP::ProcessContext context{outputs, inputs, K_BLOCK, 0.0};
                controller.active_graph()->process(context);
            }

            RigController controller = rig({48000.0, K_BLOCK, 1});
            SlotId amplifier = 0;
            SlotId effect = 0;
            SlotId strip = 0;
    };
} // namespace

TEST_F(Small_EffectsLoop, AnAmplifierWithAnEffectInItsLoopRunsAsTwoNodesOfOneSlot)
{
    build(K_AMPLIFIER);

    EXPECT_EQ(controller.nodes_of(amplifier).size(), 2u);
    EXPECT_EQ(controller.slot_order().size(), 3u);
}

TEST_F(Small_EffectsLoop, AnAmplifierWithAnEmptyLoopRunsAsOneNode)
{
    const SlotId alone = TestSupport::append_slot(controller, K_AMPLIFIER);

    EXPECT_EQ(controller.nodes_of(alone).size(), 1u);
}

TEST_F(Small_EffectsLoop, TheEffectSitsBetweenTheAmplifiersTwoNodes)
{
    build(K_AMPLIFIER);
    const Handles halves = controller.nodes_of(amplifier);
    ASSERT_EQ(halves.size(), 2u);

    EXPECT_EQ(feeders_of(effect), Handles{halves[0]});
    EXPECT_EQ(feeders_of(amplifier, 1), controller.nodes_of(effect));
    EXPECT_EQ(feeders_of(strip), Handles{halves[1]});
}

TEST_F(Small_EffectsLoop, AParameterReachesBothOfTheAmplifiersNodes)
{
    build(K_AMPLIFIER);
    const Handles halves = controller.nodes_of(amplifier);
    ASSERT_EQ(halves.size(), 2u);

    controller.set_parameter(amplifier, "presence", 0.9f);
    run_one_block();

    EXPECT_FLOAT_EQ(controller.active_graph()->node(halves[0])->get_parameter("presence"), 0.9f);
    EXPECT_FLOAT_EQ(controller.active_graph()->node(halves[1])->get_parameter("presence"), 0.9f);
}

TEST_F(Small_EffectsLoop, BypassingTheEffectJoinsTheAmplifiersTwoNodes)
{
    build(K_AMPLIFIER);

    controller.set_bypassed(effect, true);

    EXPECT_EQ(feeders_of(amplifier, 1), Handles{controller.nodes_of(amplifier).front()});
}

TEST_F(Small_EffectsLoop, BypassingTheAmplifierLeavesTheLoopsEffectInThePath)
{
    build(K_AMPLIFIER);

    controller.set_bypassed(amplifier, true);

    EXPECT_TRUE(controller.nodes_of(amplifier).empty());
    EXPECT_EQ(feeders_of(strip), controller.nodes_of(effect));
}

TEST_F(Small_EffectsLoop, RemovingTheEffectKeepsTheAmplifierInThePath)
{
    build(K_AMPLIFIER);

    controller.remove(effect);

    EXPECT_EQ(feeders_of(strip), Handles{controller.nodes_of(amplifier).back()});
}

TEST_F(Small_EffectsLoop, AProductWithNoLoopRunsAsOneNodeInFrontOfTheEffect)
{
    build(K_PEDAL);

    EXPECT_EQ(controller.nodes_of(amplifier).size(), 1u);
    EXPECT_EQ(feeders_of(effect), controller.nodes_of(amplifier));
    EXPECT_EQ(feeders_of(strip), controller.nodes_of(effect));
}

TEST_F(Small_EffectsLoop, APresetHoldsTheAmplifierOnce)
{
    build(K_AMPLIFIER);

    const nlohmann::json document = nlohmann::json::parse(controller.save_rig_to_json());

    EXPECT_EQ(document.at("nodes").size(), 3u);
}

TEST_F(Small_EffectsLoop, AReloadedPresetRunsTheEffectInTheLoop)
{
    build(K_AMPLIFIER);
    const std::string preset = controller.save_rig_to_json();

    controller.load_rig_from_json(preset);

    const std::vector<SlotId> order = controller.slot_order();
    ASSERT_EQ(order.size(), 3u);
    EXPECT_EQ(controller.nodes_of(order[0]).size(), 2u);
    EXPECT_EQ(feeders_of(order[1]), Handles{controller.nodes_of(order[0]).front()});
}
