/**************************************************************************/
/* test_path_rest.cpp                                                     */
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
 * @file test_path_rest.cpp
 * @brief Checks that a stage put to rest comes back with its gear, its settings and its place.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "applications/host_gui/path_rig.hpp"
#include "applications/host_gui/rig_products.hpp"
#include "path_rest.hpp"

using TestSupport::K_PEDAL;
using TestSupport::PathRig;
using TestSupport::SlotId;
using TestSupport::TwoRoomRig;

namespace
{
    constexpr StageAddress K_PREAMP{StageKind::Preamp, 0};

    class Small_PathRest : public TestSupport::RigProductsInMemoryRoom
    {
    };
} // namespace

TEST_F(Small_PathRest, ARestingStageKeepsItsGearsSettingsAndBypass)
{
    PathRig built(catalogue());
    built.rig.set_parameter(built.pedal, "drive", 0.71f);
    built.rig.set_bypassed(built.pedal, true);

    const RestingStage resting =
        rest_stage(built.rig, built.topology, built.applier.hidden(), {K_PREAMP, {built.pedal}});

    EXPECT_EQ(resting.address, K_PREAMP);
    ASSERT_EQ(resting.gear.size(), 1u);
    EXPECT_EQ(resting.gear[0].descriptor_id, K_PEDAL);
    EXPECT_FLOAT_EQ(resting.gear[0].parameters.at("drive"), 0.71f);
    EXPECT_TRUE(resting.gear[0].bypassed);
}

TEST_F(Small_PathRest, ACabinetThatSharesItsRoomDoesNotTakeItAlong)
{
    PathRig built(catalogue());
    const SlotId second = built.add_second_cabinet();

    const RestingStage resting = rest_stage(built.rig, built.topology, built.applier.hidden(),
                                            {{StageKind::Cabinet, 1}, {second}});

    ASSERT_TRUE(resting.cabinet.has_value());
    EXPECT_FALSE(resting.cabinet->stood_alone);
    EXPECT_TRUE(resting.cabinet->microphones.empty());
}

TEST_F(Small_PathRest, ACabinetAloneInItsRoomTakesTheMicrophonesAlong)
{
    TwoRoomRig built(catalogue());
    built.applier.add_microphone(built.topology, built.rig, 1);

    const RestingStage resting = rest_stage(built.rig, built.topology, built.applier.hidden(),
                                            {{StageKind::Cabinet, 1}, {built.second}});

    ASSERT_TRUE(resting.cabinet.has_value());
    EXPECT_TRUE(resting.cabinet->stood_alone);
    EXPECT_EQ(resting.cabinet->microphones.size(), 1u);
}

TEST_F(Small_PathRest, AWokenStageHoldsItsGearWithItsSettings)
{
    PathRig built(catalogue());
    RestingStage resting;
    resting.address = {StageKind::Loop, 0};
    resting.gear.push_back({K_PEDAL, {{"drive", 0.62f}}, {}, {}, true, false, {}});
    HiddenSlots hidden = built.applier.hidden();
    RoomMemory memory;
    RigTransaction edit(built.rig);

    wake_stage(resting, built.topology, hidden, edit, memory);

    ASSERT_EQ(built.topology.stage(resting.address).size(), 1u);
    const SlotId woken = built.topology.stage(resting.address)[0];
    EXPECT_FLOAT_EQ(built.rig.get_parameter(woken, "drive"), 0.62f);
    EXPECT_TRUE(built.rig.is_bypassed(woken));
}

TEST_F(Small_PathRest, AWokenCabinetIsRememberedAtItsPlaceUnderItsNewSlot)
{
    PathRig built(catalogue());
    const SlotId second = built.add_second_cabinet();
    const RestingStage resting = rest_stage(built.rig, built.topology, built.applier.hidden(),
                                            {{StageKind::Cabinet, 1}, {second}});
    const double place = built.room(0).find_source(second)->pose.position.y;
    built.topology.remove(second);
    HiddenSlots hidden = built.applier.hidden();
    RoomMemory memory;
    RigTransaction edit(built.rig);

    wake_stage(resting, built.topology, hidden, edit, memory);

    ASSERT_EQ(memory.cabinets.size(), 1u);
    EXPECT_EQ(memory.cabinets[0].id, built.topology.stage(resting.address).at(0));
    EXPECT_EQ(memory.cabinets[0].pose.position.y, place);
}
