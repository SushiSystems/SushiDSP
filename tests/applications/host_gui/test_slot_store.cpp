/**************************************************************************/
/* test_slot_store.cpp                                                    */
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
 * @file test_slot_store.cpp
 * @brief Checks how a rig's slots, their order and their edges follow an edit.
 * @author Mustafa Garip & Sushi Systems
 */

#include <vector>

#include <gtest/gtest.h>

#include "slot_store.hpp"

namespace
{
    using SlotId = SlotStore::SlotId;
    using Slots = std::vector<SlotId>;

    /// @brief Holds a chain of three slots, each fed by the one before it.
    class Small_SlotStore : public ::testing::Test
    {
        protected:
            Small_SlotStore()
                : first_(store_.add("a", {})), second_(store_.add("b", {})),
                  third_(store_.add("c", {}))
            {
                store_.chain_last(second_);
                store_.chain_last(third_);
            }

            SlotStore store_;
            SlotId first_;
            SlotId second_;
            SlotId third_;
    };
} // namespace

TEST_F(Small_SlotStore, ARemovedSlotIsNeverNumberedAgain)
{
    store_.remove(third_);

    EXPECT_NE(store_.add("d", {}), third_);
}

TEST_F(Small_SlotStore, RemovingASlotInsideAChainJoinsItsNeighbours)
{
    store_.remove(second_);

    EXPECT_EQ(store_.order(), (Slots{first_, third_}));
    EXPECT_EQ(store_.downstream_of(first_), (Slots{third_}));
}

TEST_F(Small_SlotStore, TheJoinedEdgeKeepsThePortsOnBothItsEnds)
{
    store_.clear_edges();
    store_.connect({first_, second_, 3, 0});
    store_.connect({second_, third_, 0, 2});

    store_.remove(second_);

    ASSERT_EQ(store_.edges().size(), 1u);
    EXPECT_EQ(store_.edges()[0].from_port, 3u);
    EXPECT_EQ(store_.edges()[0].to_port, 2u);
}

TEST_F(Small_SlotStore, AnEdgeIsHeldOnce)
{
    store_.connect({first_, second_, 0, 0});

    EXPECT_EQ(store_.edges().size(), 2u);
}

TEST_F(Small_SlotStore, MovingASlotToTheFrontFeedsTheOldFirstSlot)
{
    store_.move_before(third_, first_);

    EXPECT_EQ(store_.order(), (Slots{third_, first_, second_}));
    EXPECT_EQ(store_.downstream_of(third_), (Slots{first_}));
    EXPECT_TRUE(store_.downstream_of(second_).empty());
}

TEST_F(Small_SlotStore, OrderingASlotLeavesTheEdgesAlone)
{
    store_.order_before(third_, first_);

    EXPECT_EQ(store_.order(), (Slots{third_, first_, second_}));
    EXPECT_EQ(store_.downstream_of(second_), (Slots{third_}));
}

TEST_F(Small_SlotStore, ABranchEndsOnTheSlotTwoEdgesEnter)
{
    const SlotId join = store_.add("join", {});
    const SlotId side = store_.add("side", {});
    store_.connect({third_, join});
    store_.connect({side, join});

    const SlotStore::BranchEnd end = store_.branch_end(first_);

    EXPECT_EQ(end.slot, join);
    EXPECT_TRUE(end.is_join);
}

TEST_F(Small_SlotStore, ABranchThatRunsInACircleStillEnds)
{
    store_.connect({third_, first_});

    EXPECT_FALSE(store_.branch_end(first_).is_join);
}

TEST_F(Small_SlotStore, AClearedStoreNumbersFromZeroAgain)
{
    store_.clear();

    EXPECT_EQ(store_.add("d", {}), 0u);
    EXPECT_TRUE(store_.edges().empty());
}
