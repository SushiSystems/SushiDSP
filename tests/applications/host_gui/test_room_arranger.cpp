/**************************************************************************/
/* test_room_arranger.cpp                                                 */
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
 * @file test_room_arranger.cpp
 * @brief Checks where cabinets and microphones stand after an edit of the chain.
 * @author Mustafa Garip & Sushi Systems
 */

#include <set>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/path_rig.hpp"
#include "applications/host_gui/rig_products.hpp"
#include "room_arranger.hpp"

using TestSupport::PathRig;
using TestSupport::SlotId;

namespace
{
    /// @brief Builds a bare room with cabinet 1 on the left and cabinet 2 on the right.
    SushiDSP::Room::Arrangement two_cabinets()
    {
        SushiDSP::Room::Arrangement room;
        std::string refusal;
        room.add_source({1, {{1.0, 1.0, 0.4}, 0.0}, {}}, refusal);
        room.add_source({2, {{1.0, 3.0, 0.4}, 0.0}, {}}, refusal);
        return room;
    }

    /// @brief Builds a microphone at a place of the floor plan.
    SushiDSP::Room::MicrophonePlacement microphone(SlotId id, double x, double y)
    {
        SushiDSP::Room::MicrophonePlacement placement;
        placement.id = id;
        placement.pose.position = {x, y, 0.4};
        return placement;
    }

    class Small_RoomArranger : public TestSupport::RigProductsInMemoryRoom
    {
    };
} // namespace

TEST(Small_MicrophonesAt, AMicrophoneBelongsToTheCabinetItStandsClosestTo)
{
    SushiDSP::Room::Arrangement room = two_cabinets();
    std::string refusal;
    ASSERT_TRUE(room.add_microphone(microphone(11, 1.3, 1.2), refusal)) << refusal;
    ASSERT_TRUE(room.add_microphone(microphone(12, 1.3, 2.8), refusal)) << refusal;

    EXPECT_EQ(microphones_at(room, 1), (std::set<ui::SlotId>{11}));
    EXPECT_EQ(microphones_at(room, 2), (std::set<ui::SlotId>{12}));
}

TEST_F(Small_RoomArranger, ACabinetStaysWhereItStoodWhenAnotherOneJoins)
{
    PathRig built(catalogue());
    const double before = built.room(0).find_source(built.cabinet)->pose.position.y;

    built.add_second_cabinet();

    EXPECT_EQ(built.room(0).find_source(built.cabinet)->pose.position.y, before);
}

TEST_F(Small_RoomArranger, ACabinetFromMemoryStandsWhereTheMemorySays)
{
    PathRig built(catalogue());
    RigTransaction edit(built.rig);
    const SlotId second = edit.add(TestSupport::K_CABINET);
    ASSERT_TRUE(built.topology.insert({StageKind::Cabinet, 1}, 0, second));
    RoomMemory memory;
    memory.cabinets.push_back({second, {{1.75, 1.25, 0.4}, 0.5}, {}});

    arrange_rooms(built.topology, built.applier.hidden(), memory, edit);

    const SushiDSP::Room::Arrangement room = built.room(0);
    ASSERT_NE(room.find_source(second), nullptr);
    EXPECT_EQ(room.find_source(second)->pose.position.x, 1.75);
    EXPECT_EQ(room.find_source(second)->pose.yaw_rad, 0.5);
}

TEST_F(Small_RoomArranger, AMicrophonesPlacementTakesThePatternOfItsSlot)
{
    PathRig built(catalogue());
    const SlotId slot = built.applier.add_microphone(built.topology, built.rig, 0);
    built.rig.set_parameter(
        slot, "pattern", static_cast<float>(SushiDSP::room::PolarPattern::FigureEight));
    SushiDSP::Room::MicrophonePlacement placement = microphone(slot, 1.0, 1.0);

    read_microphone_gear(built.rig, placement);

    EXPECT_EQ(placement.pattern, SushiDSP::room::PolarPattern::FigureEight);
}
