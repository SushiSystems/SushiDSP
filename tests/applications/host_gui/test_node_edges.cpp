/**************************************************************************/
/* test_node_edges.cpp                                                    */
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
 * @file test_node_edges.cpp
 * @brief Checks which nodes rest when a slot is off, and the edges between those that run.
 * @author Mustafa Garip & Sushi Systems
 */

#include <map>
#include <set>
#include <vector>

#include <gtest/gtest.h>

#include "effects_loop_ports.hpp"
#include "node_edges.hpp"

namespace
{
    using SlotId = SlotStore::SlotId;

    /// @brief Holds a source that two channels hear, each through a strip of its own, and the bus
    /// they meet on; the first channel starts with a pedal only it hears.
    class Small_NodeEdges : public ::testing::Test
    {
        protected:
            Small_NodeEdges()
            {
                store_.connect({source_, pedal_});
                store_.connect({pedal_, first_});
                store_.connect({source_, second_});
                store_.connect({first_, bus_});
                store_.connect({second_, bus_});
            }

            /// @brief Lists the nodes that need not run.
            std::set<NodeKey> idle() const
            {
                const std::set<SlotId> looped = slots_with_loop(store_);
                return idle_nodes(store_, looped, node_edges(store_, looped));
            }

            SlotStore store_;
            SlotId source_ = store_.add("source", {});
            SlotId pedal_ = store_.add("pedal", {});
            SlotId first_ = store_.add("strip", {});
            SlotId second_ = store_.add("strip", {});
            SlotId bus_ = store_.add("bus", {});
    };
} // namespace

TEST_F(Small_NodeEdges, NoNodeRestsWhileEverySlotIsOn)
{
    EXPECT_TRUE(idle().empty());
}

TEST_F(Small_NodeEdges, WhatOnlyAnOffSlotHearsRestsWithIt)
{
    store_.find(first_)->switched_off = true;

    EXPECT_EQ(idle(), (std::set<NodeKey>{{pedal_, false}, {first_, false}}));
}

TEST_F(Small_NodeEdges, WhatOnlyAnOffSlotFeedsRestsWithIt)
{
    store_.find(pedal_)->switched_off = true;

    EXPECT_EQ(idle(), (std::set<NodeKey>{{pedal_, false}, {first_, false}}));
}

TEST_F(Small_NodeEdges, EveryNodeRestsWhenTheLastChannelIsOff)
{
    store_.find(first_)->switched_off = true;
    store_.find(second_)->switched_off = true;

    EXPECT_EQ(idle().size(), 5u);
}

TEST_F(Small_NodeEdges, NodesWiredIntoARingDoNotRestBecauseAnotherSlotIsOff)
{
    store_.connect({bus_, source_});
    store_.find(second_)->switched_off = true;

    EXPECT_EQ(idle(), (std::set<NodeKey>{{second_, false}}));
}

TEST_F(Small_NodeEdges, AnAmplifierNobodyHearsRestsWithBothItsHalves)
{
    SlotStore store;
    const SlotId amplifier = store.add("amplifier", {});
    const SlotId effect = store.add("effect", {});
    const SlotId strip = store.add("strip", {});
    store.connect({amplifier, effect, K_LOOP_SEND_PORT, 0});
    store.connect({effect, amplifier, 0, K_LOOP_RETURN_PORT});
    store.connect({amplifier, strip});
    store.find(strip)->switched_off = true;
    const std::set<SlotId> looped = slots_with_loop(store);

    EXPECT_EQ(idle_nodes(store, looped, node_edges(store, looped)),
              (std::set<NodeKey>{
                  {amplifier, false}, {amplifier, true}, {effect, false}, {strip, false}}));
}

TEST_F(Small_NodeEdges, AnEdgeIntoAMissingNodeIsLedOnToTheNextLiveOne)
{
    const std::map<NodeKey, SushiDSP::NodeHandle> live = {
        {{source_, false}, 0u}, {{second_, false}, 1u}, {{bus_, false}, 2u}};

    const std::vector<NodeEdge> bridged = bridged_edges(node_edges(store_, {}), live);

    ASSERT_EQ(bridged.size(), 3u);
    EXPECT_EQ(bridged[0].from, (NodeKey{source_, false}));
    EXPECT_EQ(bridged[0].to, (NodeKey{bus_, false}));
}
