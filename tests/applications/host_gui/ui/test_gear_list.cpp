/**************************************************************************/
/* test_gear_list.cpp                                                     */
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
 * @file test_gear_list.cpp
 * @brief Tests the list of the gear of one kind.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "gear_catalogue.hpp"
#include "ui/gear_list.hpp"

namespace
{
    /// @brief Holds the list of the rack units and the last thing chosen in it.
    class Small_GearList : public ::testing::Test
    {
        protected:
            /// @brief Draws the list and keeps what was chosen.
            void draw(const ui::Canvas& canvas)
            {
                const ui::GearChoice choice =
                    list_.draw(canvas, {0.0f, 0.0f, 300.0f, 700.0f},
                               {kind_, {100.0f, 95.0f}, search_, std::nullopt, packages_});
                gear_ = choice.gear.has_value() ? choice.gear : gear_;
                placed_ = choice.package.placed.has_value() ? choice.package.placed : placed_;
            }

            GearKind kind_ = GearKind::Rack;
            std::string search_;
            std::vector<ShelvedPackage> packages_;
            ui::GearList list_;
            std::optional<std::size_t> gear_;
            std::optional<std::string> placed_;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    draw(canvas);
                                                }};
    };
} // namespace

TEST_F(Small_GearList, TheRackUnitsAreListed)
{
    EXPECT_TRUE(screen_.shows("Program EQ"));
    EXPECT_TRUE(screen_.shows("FET Limiter"));
}

TEST_F(Small_GearList, ASearchLeavesOnlyWhatCarriesTheText)
{
    search_ = "limit";

    screen_.show();

    EXPECT_TRUE(screen_.shows("FET Limiter"));
    EXPECT_FALSE(screen_.shows("Program EQ"));
}

TEST_F(Small_GearList, ASearchThatFindsNothingSaysSo)
{
    search_ = "no such gear";

    screen_.show();

    EXPECT_TRUE(screen_.shows("Nothing by that name here."));
}

TEST_F(Small_GearList, ADoubleClickChoosesTheGear)
{
    screen_.double_click(screen_.place_of("FET Limiter"));

    EXPECT_EQ(gear_, find_gear("sushidsp.fet_limiter", std::nullopt));
}

TEST_F(Small_GearList, OneClickChoosesNoGear)
{
    screen_.click("FET Limiter");

    EXPECT_FALSE(gear_.has_value());
}

TEST_F(Small_GearList, AClosedHeadingHidesItsGear)
{
    screen_.click("Dynamics");

    EXPECT_FALSE(screen_.shows("FET Limiter"));
    EXPECT_TRUE(screen_.shows("Program EQ"));
}

TEST_F(Small_GearList, BlankGearIsNotListed)
{
    kind_ = GearKind::Pedal;

    screen_.show();

    EXPECT_FALSE(screen_.shows("Blank"));
}

TEST_F(Small_GearList, BakedGearIsListedUnderTheShippedGearOfItsKind)
{
    packages_ = {{"addons/a.sushidsp", "My limiter", "Me", "sushidsp.fet_limiter"},
                 {"addons/b.sushidsp", "My amp", "Me", "sushidsp.jmc80"}};

    screen_.show();

    EXPECT_TRUE(screen_.shows("Baked"));
    EXPECT_TRUE(screen_.shows("My limiter"));
    EXPECT_FALSE(screen_.shows("My amp"));
}

TEST_F(Small_GearList, ADoubleClickChoosesAPackage)
{
    packages_ = {{"addons/a.sushidsp", "My limiter", "Me", "sushidsp.fet_limiter"}};
    screen_.show();
    screen_.show();

    screen_.double_click(screen_.place_of("My limiter"));

    EXPECT_EQ(placed_, "addons/a.sushidsp");
    EXPECT_FALSE(gear_.has_value());
}
