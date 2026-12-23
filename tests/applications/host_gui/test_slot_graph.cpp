/**************************************************************************/
/* test_slot_graph.cpp                                                    */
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
 * @file test_slot_graph.cpp
 * @brief Checks what a rig's slots keep and what an edit publishes.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products.hpp"
#include "slot_graph.hpp"

namespace
{
    constexpr const char* K_PEDAL = "sushidsp.tubedreamer";
    constexpr const char* K_STRIP = "sushidsp.channel_strip";

    /// @brief Holds a graph of slots on the fixture's catalogue.
    class Small_SlotGraph : public TestSupport::RigProducts
    {
        protected:
            Small_SlotGraph() : graph_({48000.0, 64, 1}, {}, catalogue())
            {
            }

            SlotGraph graph_;
    };
} // namespace

TEST_F(Small_SlotGraph, ASlotAddedWithoutPublishingWaitsForThePublish)
{
    const SlotGraph::SlotId pedal = graph_.add_node(K_PEDAL, false);
    const std::size_t before = graph_.nodes_of(pedal).size();

    graph_.publish();

    EXPECT_EQ(before, 0u);
    EXPECT_EQ(graph_.nodes_of(pedal).size(), 1u);
}

TEST_F(Small_SlotGraph, ASnapshotRestoredIntoANewSlotHoldsTheSameValues)
{
    const SlotGraph::SlotId pedal = graph_.add_node(K_PEDAL);
    graph_.set_parameter(pedal, "drive", 0.77f);
    const std::optional<SlotSnapshot> kept = graph_.snapshot(pedal);
    ASSERT_TRUE(kept.has_value());
    graph_.remove(pedal);

    const SlotGraph::SlotId back = graph_.restore(*kept);

    EXPECT_NE(back, pedal);
    EXPECT_FLOAT_EQ(graph_.get_parameter(back, "drive"), 0.77f);
}

TEST_F(Small_SlotGraph, ASlotThatIsNotLiveHasNoSnapshot)
{
    EXPECT_FALSE(graph_.snapshot(42).has_value());
}

TEST_F(Small_SlotGraph, AStripThatHeardNothingReadsAPeakOfZero)
{
    const SlotGraph::SlotId strip = graph_.add_node(K_STRIP);

    EXPECT_EQ(graph_.take_peak(strip), 0.0f);
}

TEST_F(Small_SlotGraph, ASlotWithoutAMeterReadsAPeakOfZero)
{
    EXPECT_EQ(graph_.take_peak(graph_.add_node(K_PEDAL)), 0.0f);
    EXPECT_EQ(graph_.take_peak(42), 0.0f);
}

TEST_F(Small_SlotGraph, AClearedGraphForgetsItsShape)
{
    graph_.add_node(K_PEDAL);
    graph_.set_shape(RigShape{});

    graph_.clear();

    EXPECT_TRUE(graph_.slot_order().empty());
    EXPECT_FALSE(graph_.shape().has_value());
}
