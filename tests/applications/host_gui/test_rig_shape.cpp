/**************************************************************************/
/* test_rig_shape.cpp                                                     */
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
 * @file test_rig_shape.cpp
 * @brief Checks that every hidden slot of a rig is visited once.
 * @author Mustafa Garip & Sushi Systems
 */

#include <vector>

#include <gtest/gtest.h>

#include "rig_shape.hpp"

namespace
{
    /// @brief Builds a record with one cabinet strip, one room and one microphone in it.
    HiddenSlots small_mixer()
    {
        HiddenSlots hidden;
        hidden.cabinet_strips[1] = 1;
        hidden.master_strip = 2;
        RoomSlots room;
        room.room = 3;
        room.microphones.push_back({4, 5});
        room.bus_feeders = {5};
        hidden.rooms.push_back(room);
        return hidden;
    }

    /// @brief Collects the ids a visit reaches.
    struct Collector
    {
            std::vector<ui::SlotId>& ids; ///< Receives the ids.

            void operator()(ui::SlotId& id)
            {
                ids.push_back(id);
            }
    };
} // namespace

TEST(Small_RigShape, EverySlotThatIsBuiltIsVisited)
{
    HiddenSlots hidden = small_mixer();
    std::vector<ui::SlotId> visited;

    hidden.for_each_slot(Collector{visited});

    EXPECT_EQ(visited, (std::vector<ui::SlotId>{1, 2, 3, 4, 5}));
}

TEST(Small_RigShape, RenamingReachesTheFeedersToo)
{
    HiddenSlots hidden = small_mixer();

    hidden.for_each_id(
        [](ui::SlotId& id)
        {
            id += 100;
        });

    EXPECT_EQ(hidden.rooms[0].microphones[0].strip, 105u);
    EXPECT_EQ(hidden.rooms[0].bus_feeders, (std::vector<ui::SlotId>{105}));
}

TEST(Small_RigShape, TheMicrophonesOfEveryRoomAreCounted)
{
    HiddenSlots hidden = small_mixer();
    hidden.rooms.push_back(hidden.rooms[0]);

    EXPECT_EQ(hidden.microphone_count(), 2u);
}
