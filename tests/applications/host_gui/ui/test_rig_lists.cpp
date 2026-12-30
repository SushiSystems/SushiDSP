/**************************************************************************/
/* test_rig_lists.cpp                                                     */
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
 * @file test_rig_lists.cpp
 * @brief Tests what the lists beside the rig show and what a choice in them does.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/room_preset.hpp>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/rig_lists.hpp"
#include "ui/studio_view.hpp"

namespace
{
    /// @brief Points at the tab of the rack units, the last one.
    constexpr ui::Vec2 K_RACK_TAB{261.0f, 93.0f};

    /// @brief Points at the last of the four lists beside the cabinets.
    constexpr ui::Vec2 K_FURNITURE{261.0f, 144.0f};

    /// @brief Holds the lists over the starter rig.
    class Small_RigLists : public TestSupport::EditedRig
    {
        protected:
            /// @brief Selects a slot and draws the frame that follows it.
            void select(SlotId slot)
            {
                editor_.select(slot);
                screen_.show();
            }

            ui::StudioView studio_{"no such folder"};
            ui::Notice notice_;
            ui::Page page_ = ui::Page::Mixer;
            ui::RigLists lists_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    lists_.draw(canvas, {310.0f, 848.0f},
                                {editor_, editor_, rig_, rig_, rig_, shelf_, saved_rooms_, studio_,
                                 notice_, page_});
                }};
    };
} // namespace

TEST_F(Small_RigLists, SelectedGearTurnsToItsTab)
{
    select(slot_in(StageKind::Amplifier));
    const bool amplifiers = screen_.shows("5051") && !screen_.shows("Cabinet 4x12");

    select(slot_in(StageKind::Cabinet));

    EXPECT_TRUE(amplifiers);
    EXPECT_TRUE(screen_.shows("Cabinet 4x12"));
}

TEST_F(Small_RigLists, ATabTurnedByHandStaysWhileTheSelectionDoes)
{
    select(slot_in(StageKind::Amplifier));

    screen_.click(K_RACK_TAB);
    screen_.show();

    EXPECT_TRUE(screen_.shows("Program EQ"));
}

TEST_F(Small_RigLists, ADoubleClickedAmplifierTakesTheChainAndTurnsToTheGear)
{
    select(slot_in(StageKind::Amplifier));

    screen_.double_click(screen_.place_of("5051"));

    EXPECT_EQ(rig_.descriptor_id(slot_in(StageKind::Amplifier)), "sushidsp.amp5051");
    EXPECT_EQ(page_, ui::Page::Gear);
}

TEST_F(Small_RigLists, AClickedRoomIsMovedInto)
{
    using namespace SushiDSP::room;
    select(slot_in(StageKind::Cabinet));
    screen_.click("Room");

    screen_.click("Bathroom");

    EXPECT_DOUBLE_EQ(editor_.room(0).shell().dimensions.x,
                     room_preset(RoomKind::Bathroom).scene().dimensions.x);
}

TEST_F(Small_RigLists, TheMicrophonesAndTheFurnitureStandBesideTheCabinets)
{
    select(slot_in(StageKind::Cabinet));
    screen_.click("Mic");
    const bool microphones = screen_.shows("DM 421");

    screen_.click(K_FURNITURE);

    EXPECT_TRUE(microphones);
    EXPECT_TRUE(screen_.shows("Drag one into the room."));
    EXPECT_FALSE(screen_.shows("DM 421"));
}
