/**************************************************************************/
/* test_rig_graph_builder.cpp                                             */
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
 * @file test_rig_graph_builder.cpp
 * @brief Checks which nodes and edges a store of slots is built into.
 * @author Mustafa Garip & Sushi Systems
 */

#include <memory>
#include <stdexcept>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products.hpp"
#include "effects_loop_ports.hpp"
#include "gear_maker.hpp"
#include "rig_graph_builder.hpp"

namespace
{
    constexpr const char* K_PEDAL = "sushidsp.tubedreamer";
    constexpr const char* K_AMPLIFIER = "sushidsp.jmc80";

    /// @brief Holds a store and a builder on the fixture's catalogue.
    class Small_RigGraphBuilder : public TestSupport::RigProducts
    {
        protected:
            Small_RigGraphBuilder()
                : maker_({48000.0, 64, 1}, catalogue(), programs()),
                  builder_({48000.0, 64, 1}, maker_)
            {
            }

            /// @brief Builds the store as it is played, bypassed slots left out.
            std::unique_ptr<SushiDSP::RigGraph> build()
            {
                return builder_.build(store_, true, nodes_);
            }

            SlotStore store_;
            GearMaker maker_;
            RigGraphBuilder builder_;
            RigGraphBuilder::NodesBySlot nodes_;
    };
} // namespace

TEST_F(Small_RigGraphBuilder, EveryListedSlotRunsAsANode)
{
    const SlotStore::SlotId pedal = store_.add(K_PEDAL, {});
    const SlotStore::SlotId amplifier = store_.add(K_AMPLIFIER, {});
    store_.connect({pedal, amplifier});

    const std::unique_ptr<SushiDSP::RigGraph> graph = build();

    ASSERT_NE(graph, nullptr);
    EXPECT_EQ(nodes_.size(), 2u);
    EXPECT_NE(nodes_.at(pedal).main, nodes_.at(amplifier).main);
}

TEST_F(Small_RigGraphBuilder, ASlotOfAnUnlistedProductIsLeftOut)
{
    const SlotStore::SlotId unknown = store_.add("no.such.product", {});
    store_.add(K_PEDAL, {});

    build();

    EXPECT_EQ(nodes_.count(unknown), 0u);
    EXPECT_EQ(nodes_.size(), 1u);
}

TEST_F(Small_RigGraphBuilder, ABypassedSlotIsBuiltOnlyForAPreset)
{
    const SlotStore::SlotId pedal = store_.add(K_PEDAL, {});
    store_.connect({pedal, store_.add(K_AMPLIFIER, {})});
    store_.find(pedal)->bypassed = true;

    build();
    const std::size_t played = nodes_.count(pedal);
    builder_.build(store_, false, nodes_);

    EXPECT_EQ(played, 0u);
    EXPECT_EQ(nodes_.count(pedal), 1u);
}

TEST_F(Small_RigGraphBuilder, ASlotThatIsOffIsBuiltOnlyForAPreset)
{
    const SlotStore::SlotId pedal = store_.add(K_PEDAL, {});
    store_.connect({pedal, store_.add(K_AMPLIFIER, {})});
    store_.find(pedal)->switched_off = true;

    build();
    const std::size_t played = nodes_.count(pedal);
    builder_.build(store_, false, nodes_);

    EXPECT_EQ(played, 0u);
    EXPECT_EQ(nodes_.count(pedal), 1u);
}

TEST_F(Small_RigGraphBuilder, ARigThatIsOffAltogetherIsNotAnEmptyGraph)
{
    // An empty graph passes its input on, which is what a rig without gear does.
    store_.find(store_.add(K_PEDAL, {}))->switched_off = true;

    const std::unique_ptr<SushiDSP::RigGraph> graph = build();

    EXPECT_FALSE(graph->is_empty());
    EXPECT_TRUE(nodes_.empty());
}

TEST_F(Small_RigGraphBuilder, AnEffectInTheLoopSplitsTheAmplifierInTwo)
{
    const SlotStore::SlotId amplifier = store_.add(K_AMPLIFIER, {});
    const SlotStore::SlotId effect = store_.add(K_PEDAL, {});
    store_.connect({amplifier, effect, K_LOOP_SEND_PORT, 0});
    store_.connect({effect, amplifier, 0, K_LOOP_RETURN_PORT});

    build();

    EXPECT_TRUE(nodes_.at(amplifier).power_amp.has_value());
    EXPECT_FALSE(nodes_.at(effect).power_amp.has_value());
}

TEST_F(Small_RigGraphBuilder, ACircleOfEdgesIsRefused)
{
    const SlotStore::SlotId first = store_.add(K_PEDAL, {});
    const SlotStore::SlotId second = store_.add(K_PEDAL, {});
    store_.connect({first, second});
    store_.connect({second, first});

    EXPECT_THROW(build(), std::runtime_error);
}
