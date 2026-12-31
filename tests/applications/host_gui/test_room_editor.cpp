/**************************************************************************/
/* test_room_editor.cpp                                                   */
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
 * @file test_room_editor.cpp
 * @brief Tests the edits of the rooms of a rig.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "room_editor.hpp"

namespace
{
    /// @brief Holds the starter rig, whose room renders nothing.
    class Small_RoomEditor : public TestSupport::EditedRig
    {
    };
} // namespace

TEST_F(Small_RoomEditor, ARoomIsComputedWhileItsListenerIsOn)
{
    const SushiDSP::room::RoomHost* const before = rooms_.room_node(0);

    mixer_.set_switched_off(*editor_.hidden().rooms[0].listener_strip, false);

    EXPECT_EQ(before, nullptr);
    EXPECT_NE(rooms_.room_node(0), nullptr);
}

TEST_F(Small_RoomEditor, ARoomThatIsNotComputedKeepsItsEditsAndTheyReachItsNode)
{
    SushiDSP::Room::Arrangement room = rooms_.room(0);
    SushiDSP::Room::Pose listener = room.listener();
    listener.position.x += 0.25;
    room.set_listener(listener);

    rooms_.arrange_room(0, room);
    mixer_.set_switched_off(*editor_.hidden().rooms[0].listener_strip, false);

    ASSERT_NE(rooms_.room_node(0), nullptr);
    EXPECT_EQ(rooms_.room_node(0)->arrangement().listener().position.x, listener.position.x);
}

TEST_F(Small_RoomEditor, AMicrophoneRefusedForItsRoomLeavesAReason)
{
    EXPECT_FALSE(rooms_.add_microphone(7).has_value());
    EXPECT_NE(chain_.error(), "");
}

TEST_F(Small_RoomEditor, AnAddedMicrophoneStandsInItsRoom)
{
    const std::optional<SlotId> added = rooms_.add_microphone(0);

    ASSERT_TRUE(added.has_value());
    EXPECT_NE(rooms_.room(0).find_microphone(*added), nullptr);
}

TEST_F(Small_RoomEditor, ACabinetMovedToANewRoomOpensIt)
{
    chain_.set_chain_type(ChainType::TwoWay);
    const SlotId moved = chain_.topology().stage({StageKind::Cabinet, 1}).at(0);

    EXPECT_TRUE(rooms_.move_cabinet(1, 1));

    EXPECT_EQ(rooms_.room_count(), 2u);
    EXPECT_NE(rooms_.room(1).find_source(moved), nullptr);
}
