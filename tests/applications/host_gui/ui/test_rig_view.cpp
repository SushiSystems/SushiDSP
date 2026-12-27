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

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "tuner.hpp"
#include "ui/rig_view.hpp"

namespace
{
    constexpr ui::Vec2 K_VIEW{1440.0f, 788.0f};

    /// @brief Holds the view over the starter rig, on the page of the gear.
    class Small_RigView : public TestSupport::EditedRig
    {
        protected:
            /// @brief Selects a slot and draws the frame that follows it.
            void select(SlotId slot)
            {
                editor_.select(slot);
                screen_.show();
            }

            /// @brief Names what the view works on.
            ui::RigView::Surroundings surroundings()
            {
                return {editor_, editor_, editor_, rig_,   rig_, rig_,
                        shelf_,  notice_, tuner_,  muted_, page_};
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

TEST_F(Small_RigView, ASelectedCabinetOpensTheRoomItStandsIn)
{
    select(slot_in(StageKind::Amplifier));
    const bool room_over_the_amplifier = screen_.shows("Ceiling");

    select(slot_in(StageKind::Cabinet));

    EXPECT_FALSE(room_over_the_amplifier);
    EXPECT_TRUE(screen_.shows("Ceiling"));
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
