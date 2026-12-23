/**************************************************************************/
/* test_slot_rooms.cpp                                                    */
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
 * @file test_slot_rooms.cpp
 * @brief Checks what a room slot remembers and when it reaches the room node.
 * @author Mustafa Garip & Sushi Systems
 */

#include <chrono>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/in_memory_room.hpp"
#include "hrtf_files.hpp"
#include "slot_rooms.hpp"

namespace
{
    /// @brief Holds room slots on a clock the case moves, with a room node in slot 3.
    class Small_SlotRooms : public ::testing::Test
    {
        protected:
            Small_SlotRooms()
                : rooms_(48000.0,
                         [this]
                         {
                             return now_;
                         },
                         files_)
            {
                rooms_.node_built(3, node_);
            }

            /// @brief Returns the starter room with its listener moved along x.
            SushiDSP::Room::Arrangement room_with_listener_at(double x) const
            {
                SushiDSP::Room::Arrangement room = rooms_.arrangement(3);
                SushiDSP::Room::Pose listener = room.listener();
                listener.position.x = x;
                room.set_listener(listener);
                return room;
            }

            std::chrono::steady_clock::time_point now_{std::chrono::seconds(100)};
            SushiDSP::host::InMemoryHrtfFiles files_;
            SlotRooms rooms_;
            TestSupport::InMemoryRoom node_;
            std::string error_;
    };
} // namespace

TEST_F(Small_SlotRooms, AnArrangementReachesTheLiveRoomAtOnce)
{
    EXPECT_TRUE(rooms_.arrange(3, room_with_listener_at(2.25), &node_, error_)) << error_;

    EXPECT_EQ(node_.arrangement().listener().position.x, 2.25);
    EXPECT_EQ(rooms_.publishes(3), 1u);
}

TEST_F(Small_SlotRooms, ASecondOneWithinTheIntervalWaitsForReclaim)
{
    rooms_.arrange(3, room_with_listener_at(2.25), &node_, error_);
    rooms_.arrange(3, room_with_listener_at(2.5), &node_, error_);
    const double before = node_.arrangement().listener().position.x;
    now_ += std::chrono::seconds(1);

    rooms_.reclaim(3, node_);

    EXPECT_EQ(before, 2.25);
    EXPECT_EQ(node_.arrangement().listener().position.x, 2.5);
}

TEST_F(Small_SlotRooms, ARefusedArrangementLeavesTheStoredOne)
{
    ASSERT_TRUE(rooms_.arrange(3, room_with_listener_at(2.25), &node_, error_));

    EXPECT_FALSE(rooms_.arrange(3, room_with_listener_at(900.0), &node_, error_));

    EXPECT_NE(error_, "");
    EXPECT_EQ(rooms_.arrangement(3).listener().position.x, 2.25);
}

TEST_F(Small_SlotRooms, AStoredArrangementIsGivenToTheNextNode)
{
    rooms_.store(3, room_with_listener_at(2.75));
    TestSupport::InMemoryRoom fresh;

    rooms_.restore(3, fresh);

    EXPECT_EQ(fresh.arrangement().listener().position.x, 2.75);
}

TEST_F(Small_SlotRooms, ASlotGivenAnArrangementHostsARoomBeforeItHasANode)
{
    const bool before = rooms_.hosts(8);

    ASSERT_TRUE(rooms_.arrange(8, room_with_listener_at(2.25), nullptr, error_)) << error_;

    EXPECT_FALSE(before);
    EXPECT_TRUE(rooms_.hosts(8));
}

TEST_F(Small_SlotRooms, AMissingHrtfFileIsReportedAndNoPathIsKept)
{
    EXPECT_FALSE(rooms_.load_hrtf("memory/none.hrtf", {{3, &node_}}, error_));

    EXPECT_NE(error_, "");
    EXPECT_EQ(rooms_.hrtf_path(), "");
}
