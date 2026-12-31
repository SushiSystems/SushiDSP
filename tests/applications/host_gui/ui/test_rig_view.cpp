/**************************************************************************/
/* test_rig_view.cpp                                                      */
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
 * @file test_rig_view.cpp
 * @brief Checks which page of a rig stands over its chain.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "tuner.hpp"
#include "ui/rig_view.hpp"

namespace
{
    constexpr ui::Vec2 K_VIEW{1440.0f, 788.0f};

    /// @brief Points at the cabinets' tab of the list of gear.
    constexpr ui::Vec2 K_CABINETS_TAB{1320.0f, 93.0f};

    /// @brief Points at the third of the lists of that tab, the rooms.
    constexpr ui::Vec2 K_ROOMS_LIST{1320.0f, 144.0f};

    /// @brief Points at the middle of the room, left of the pane that edits it.
    constexpr ui::Vec2 K_ROOM{415.0f, 270.0f};

    /// @brief Holds the view over the starter rig, on the page of the gear.
    class Small_RigView : public TestSupport::EditedRig
    {
        protected:
            /// @brief Selects a slot and draws the frame that follows it.
            void select(SlotId slot)
            {
                chain_.select(slot);
                screen_.show();
            }

            /// @brief Names what the view works on.
            ui::RigView::Surroundings surroundings()
            {
                return {chain_, cabinets_,    rooms_,  mixer_, rig_,   rig_, rig_,
                        shelf_, saved_rooms_, notice_, tuner_, muted_, page_};
            }

            ui::RigView view_{"no such folder"};
            ui::Notice notice_;
            Tuner tuner_;
            bool muted_ = false;
            ui::Page page_ = ui::Page::Gear;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    view_.draw(canvas, K_VIEW, surroundings());
                                                },
                                                K_VIEW};
    };
} // namespace

TEST_F(Small_RigView, ASelectedCabinetOpensOnItsBoxEveryTime)
{
    select(slot_in(StageKind::Amplifier));
    const bool over_the_amplifier = screen_.shows("Open back");
    select(slot_in(StageKind::Cabinet));
    screen_.click(ui::Vec2{223.0f, 28.0f});
    const bool left_at_the_room = screen_.shows("Ceiling");

    select(slot_in(StageKind::Amplifier));
    select(slot_in(StageKind::Cabinet));

    EXPECT_FALSE(over_the_amplifier);
    EXPECT_TRUE(left_at_the_room);
    EXPECT_TRUE(screen_.shows("Open back"));
}

TEST_F(Small_RigView, AMicrophoneDraggedFromTheListOverAnAmplifierOpensTheRoomAndLandsInIt)
{
    const std::size_t before = rooms_.room(0).microphones().size();
    select(slot_in(StageKind::Amplifier));
    screen_.click(K_CABINETS_TAB);
    screen_.click("Mic");

    screen_.drag(screen_.place_of("DM 421"), K_ROOM);

    EXPECT_EQ(rooms_.room(0).microphones().size(), before + 1u);
    EXPECT_EQ(chain_.selected(), slot_in(StageKind::Cabinet));
    EXPECT_TRUE(screen_.shows("Proximity effect"));
}

TEST_F(Small_RigView, ASavedRoomChosenInTheListIsMovedInto)
{
    SushiDSP::room::RoomScene shell = rooms_.room(0).shell();
    shell.dimensions.z += 0.25;
    SushiDSP::Room::Arrangement attic = rooms_.room(0);
    attic.set_shell(shell);
    std::string reason;
    shelf_folder_.add_directory("rooms", {{"Attic.sdroom", false}});
    ASSERT_TRUE(saved_rooms_.put("Attic", attic, reason)) << reason;
    select(slot_in(StageKind::Cabinet));
    screen_.click(K_ROOMS_LIST);
    screen_.turn_wheel({1285.0f, 500.0f}, -20.0f);

    screen_.click("Attic");

    EXPECT_DOUBLE_EQ(rooms_.room(0).shell().dimensions.z, shell.dimensions.z);
}

TEST_F(Small_RigView, GearAddedFromTheListTurnsThePageBackToTheGear)
{
    select(slot_in(StageKind::Amplifier));
    page_ = ui::Page::Mixer;
    screen_.show();

    screen_.double_click(screen_.place_of("5051"));

    EXPECT_EQ(page_, ui::Page::Gear);
    EXPECT_EQ(rig_.descriptor_id(slot_in(StageKind::Amplifier)), "sushidsp.amp5051");
}

TEST_F(Small_RigView, GearTurnsToItsInsideAndBack)
{
    select(slot_in(StageKind::Amplifier));
    screen_.click("Inside");
    const bool turned = screen_.shows("Your code");

    screen_.click("Front");

    EXPECT_TRUE(turned);
    EXPECT_FALSE(screen_.shows("Your code"));
}

TEST_F(Small_RigView, TheRearOfAnAmplifierTurnsBackWithTheFrontButton)
{
    select(slot_in(StageKind::Amplifier));
    screen_.click("Rear");
    screen_.show();
    const bool turned = screen_.shows("Trim");

    screen_.click("Front");
    screen_.show();

    EXPECT_TRUE(turned);
    EXPECT_FALSE(screen_.shows("Trim"));
}

TEST_F(Small_RigView, ADroppedPackageStandsOnTheShelf)
{
    SushiDSP::GearDesign gear;
    gear.name = "Mine";
    gear.base = "sushidsp.jmc80";
    shelf_files_.add("downloads/one.sushidsp", SushiDSP::package_to_bytes(gear));

    EXPECT_EQ(view_.take_file(surroundings(), "downloads/one.sushidsp"), "");

    EXPECT_TRUE(shelf_files_.exists("addons/Mine.sushidsp"));
}

TEST_F(Small_RigView, ADroppedPackageThatCannotBeReadSaysWhy)
{
    shelf_files_.add("downloads/one.sushidsp", "no package");

    EXPECT_NE(view_.take_file(surroundings(), "downloads/one.sushidsp").value(), "");
}

TEST_F(Small_RigView, AnAmplifierChangedInFrontOfAnotherCabinetAsksWhichOneToHear)
{
    select(slot_in(StageKind::Amplifier));

    screen_.double_click(screen_.place_of("5051"));
    screen_.show();

    EXPECT_TRUE(screen_.shows("Which cabinet?"));
    EXPECT_TRUE(screen_.shows("Keep the old one"));
}
