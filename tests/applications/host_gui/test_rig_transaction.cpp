/**************************************************************************/
/* test_rig_transaction.cpp                                               */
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
 * @file test_rig_transaction.cpp
 * @brief Checks that a transaction edits a rig and takes every edit back.
 * @author Mustafa Garip & Sushi Systems
 */

#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/path_rig.hpp"
#include "applications/host_gui/rig_products.hpp"
#include "rig_transaction.hpp"

using TestSupport::count_of;
using TestSupport::has_edge;
using TestSupport::K_PEDAL;
using TestSupport::PathRig;
using TestSupport::SlotId;

namespace
{
    class Small_RigTransaction : public TestSupport::RigProductsInMemoryRoom
    {
    };
} // namespace

TEST_F(Small_RigTransaction, RollingBackRemovesAnAddedSlot)
{
    PathRig built(catalogue());
    RigTransaction edit(built.rig);
    edit.add(K_PEDAL);
    ASSERT_EQ(count_of(built.rig, K_PEDAL), 2u);

    edit.roll_back();

    EXPECT_EQ(count_of(built.rig, K_PEDAL), 1u);
}

TEST_F(Small_RigTransaction, RollingBackBuildsARemovedSlotAgainWithItsValues)
{
    PathRig built(catalogue());
    built.rig.set_parameter(built.pedal, "drive", 0.83f);
    RigTransaction edit(built.rig);
    edit.remove(built.pedal);

    const RigTransaction::Renames renames = edit.roll_back();

    const SlotId pedal = renames.at(built.pedal);
    EXPECT_EQ(built.rig.descriptor_id(pedal), K_PEDAL);
    EXPECT_FLOAT_EQ(built.rig.get_parameter(pedal, "drive"), 0.83f);
    EXPECT_TRUE(has_edge(built.rig, pedal, built.amplifier));
}

TEST_F(Small_RigTransaction, RollingBackRestoresAParameterWrittenTwice)
{
    PathRig built(catalogue());
    built.rig.set_parameter(built.pedal, "drive", 0.4f);
    RigTransaction edit(built.rig);
    edit.write(built.pedal, "drive", 0.6f);
    edit.write(built.pedal, "drive", 0.9f);

    edit.roll_back();

    EXPECT_FLOAT_EQ(built.rig.get_parameter(built.pedal, "drive"), 0.4f);
}

TEST_F(Small_RigTransaction, RollingBackRestoresAnArrangedRoom)
{
    PathRig built(catalogue());
    const SlotId room = *built.applier.hidden().rooms[0].room;
    const double before = built.room(0).listener().position.x;
    SushiDSP::Room::Arrangement moved = built.room(0);
    moved.set_listener({{before + 0.5, 1.0, 1.2}, 0.0});
    RigTransaction edit(built.rig);
    edit.arrange(room, moved);

    edit.roll_back();

    EXPECT_EQ(built.room(0).listener().position.x, before);
}

TEST_F(Small_RigTransaction, ARoomFromBeforeStaysReadableAfterItIsArranged)
{
    PathRig built(catalogue());
    const SlotId room = *built.applier.hidden().rooms[0].room;
    SushiDSP::Room::Arrangement emptied = built.room(0);
    ASSERT_TRUE(emptied.remove_source(built.cabinet));
    RigTransaction edit(built.rig);
    edit.arrange(room, emptied);

    ASSERT_NE(edit.room_before(room), nullptr);
    EXPECT_NE(edit.cabinet_before(built.cabinet), nullptr);
    EXPECT_EQ(edit.cabinet_before(built.pedal), nullptr);
}

TEST_F(Small_RigTransaction, RemovingASlotThatIsNotLiveIsIgnored)
{
    PathRig built(catalogue());
    const std::vector<SlotId> before = built.rig.slot_order();
    RigTransaction edit(built.rig);

    edit.remove(9999);

    EXPECT_EQ(built.rig.slot_order(), before);
}
