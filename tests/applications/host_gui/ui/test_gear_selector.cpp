/**************************************************************************/
/* test_gear_selector.cpp                                                 */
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
 * @file test_gear_selector.cpp
 * @brief Checks what the list offers and what a click in it chooses.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "gear_catalogue.hpp"
#include "ui/gear_selector.hpp"

namespace
{
    using SushiDSP::room::MicrophoneKind;
    using SushiDSP::room::RoomKind;

    /// @brief Holds the list and the last thing chosen in it.
    class Small_GearSelector : public ::testing::Test
    {
        protected:
            /// @brief Draws the list and keeps what was chosen.
            void draw(const ui::Canvas& canvas)
            {
                const ui::SelectorChoice choice =
                    selector_.draw(canvas, {310.0f, 848.0f}, {}, packages_);
                gear_ = choice.gear.has_value() ? choice.gear : gear_;
                room_ = choice.room.has_value() ? choice.room : room_;
                microphone_ = choice.microphone.has_value() ? choice.microphone : microphone_;
                placed_ = choice.package.placed.has_value() ? choice.package.placed : placed_;
            }

            /// @brief Turns to the list of one kind of gear.
            void show(GearKind kind)
            {
                selector_.show(ui::tab_of(kind));
                screen_.show();
            }

            ui::GearSelector selector_;
            std::optional<std::size_t> gear_;
            std::optional<RoomKind> room_;
            std::optional<MicrophoneKind> microphone_;
            std::optional<std::string> placed_;
            std::vector<ShelvedPackage> packages_;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    draw(canvas);
                                                }};
    };
} // namespace

TEST_F(Small_GearSelector, TheRackTabListsTheRackUnits)
{
    show(GearKind::Rack);

    EXPECT_TRUE(screen_.shows("Program EQ"));
    EXPECT_TRUE(screen_.shows("FET Limiter"));
}

TEST_F(Small_GearSelector, ASearchLeavesOnlyWhatCarriesTheText)
{
    show(GearKind::Rack);
    screen_.click("Search gear");

    screen_.type("limit");

    EXPECT_TRUE(screen_.shows("FET Limiter"));
    EXPECT_FALSE(screen_.shows("Program EQ"));
}

TEST_F(Small_GearSelector, ADoubleClickChoosesTheGear)
{
    show(GearKind::Rack);

    screen_.double_click(screen_.place_of("FET Limiter"));

    EXPECT_EQ(gear_, find_gear("sushidsp.fet_limiter", std::nullopt));
}

TEST_F(Small_GearSelector, OneClickChoosesNoGear)
{
    show(GearKind::Rack);

    screen_.click("FET Limiter");

    EXPECT_FALSE(gear_.has_value());
}

TEST_F(Small_GearSelector, AClosedHeadingHidesItsGear)
{
    show(GearKind::Rack);

    screen_.click("Dynamics");

    EXPECT_FALSE(screen_.shows("FET Limiter"));
    EXPECT_TRUE(screen_.shows("Program EQ"));
}

TEST_F(Small_GearSelector, AClickChoosesAMicrophone)
{
    show(GearKind::Cabinet);
    screen_.click("Mic");

    screen_.click("DM 421");

    EXPECT_EQ(microphone_, MicrophoneKind::Dm421);
}

TEST_F(Small_GearSelector, AClickChoosesARoom)
{
    show(GearKind::Cabinet);
    screen_.click("Room");

    screen_.click("Bathroom");

    EXPECT_EQ(room_, RoomKind::Bathroom);
}

TEST_F(Small_GearSelector, BakedGearIsListedUnderTheShippedGearOfItsKind)
{
    packages_ = {{"addons/a.sushidsp", "My limiter", "Me", "sushidsp.fet_limiter"},
                 {"addons/b.sushidsp", "My amp", "Me", "sushidsp.jmc80"}};
    show(GearKind::Rack);

    EXPECT_TRUE(screen_.shows("Baked"));
    EXPECT_TRUE(screen_.shows("My limiter"));
    EXPECT_FALSE(screen_.shows("My amp"));
}

TEST_F(Small_GearSelector, ADoubleClickChoosesAPackage)
{
    packages_ = {{"addons/a.sushidsp", "My limiter", "Me", "sushidsp.fet_limiter"}};
    show(GearKind::Rack);

    screen_.double_click(screen_.place_of("My limiter"));

    EXPECT_EQ(placed_, "addons/a.sushidsp");
    EXPECT_FALSE(gear_.has_value());
}
