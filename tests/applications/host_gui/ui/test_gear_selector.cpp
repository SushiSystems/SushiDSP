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
 * @brief Tests the tabs, the lists and the search field gear is chosen with.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/gear_selector.hpp"
#include "ui/geometry.hpp"
#include "ui/theme.hpp"

namespace
{
    /// @brief Points at the first and the second of two tabs.
    constexpr ui::Vec2 K_FIRST_TAB{84.0f, 93.0f};
    constexpr ui::Vec2 K_SECOND_TAB{226.0f, 93.0f};

    /// @brief Holds the column over a tab of one list and a tab of two, which write their names.
    class Small_GearSelector : public ::testing::Test
    {
        protected:
            /// @brief Returns a list that writes a line and keeps the search it was given.
            ui::SelectorList list(const char* name, const std::string& line)
            {
                return {name, [this, line](const ui::Canvas& canvas, const ui::Rect& rect,
                                           const std::string& search)
                        {
                            canvas.text({rect.x, rect.y + 20.0f}, line,
                                        {ui::FontFace::Regular, 15.0f, ui::palette().ink});
                            search_ = search;
                        }};
            }

            std::string search_;
            std::vector<ui::SelectorTab> tabs_{
                {ui::Icon::Pedal, "First", {list("Alone", "list of drums")}},
                {ui::Icon::Rack,
                 "Second",
                 {list("Horns", "list of horns"), list("Strings", "list of strings")}}};
            ui::GearSelector selector_;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    selector_.draw(canvas, {310.0f, 848.0f}, tabs_);
                                                }};
    };
} // namespace

TEST_F(Small_GearSelector, ATabOfOneListShowsItWithoutAButton)
{
    EXPECT_TRUE(screen_.shows("list of drums"));
    EXPECT_FALSE(screen_.shows("Alone"));
}

TEST_F(Small_GearSelector, AClickedTabShowsItsFirstList)
{
    screen_.click(K_SECOND_TAB);

    EXPECT_TRUE(screen_.shows("list of horns"));
    EXPECT_FALSE(screen_.shows("list of drums"));
}

TEST_F(Small_GearSelector, AClickedNameTurnsToItsList)
{
    screen_.click(K_SECOND_TAB);

    screen_.click("Strings");

    EXPECT_TRUE(screen_.shows("list of strings"));
    EXPECT_FALSE(screen_.shows("list of horns"));
}

TEST_F(Small_GearSelector, ATabClickedAgainKeepsTheListItWasLeftOn)
{
    screen_.click(K_SECOND_TAB);
    screen_.click("Strings");
    screen_.click(K_FIRST_TAB);

    screen_.click(K_SECOND_TAB);

    EXPECT_TRUE(screen_.shows("list of strings"));
}

TEST_F(Small_GearSelector, ATabTurnedToFromOutsideOpensOnItsFirstList)
{
    screen_.click(K_SECOND_TAB);
    screen_.click("Strings");
    screen_.click(K_FIRST_TAB);

    selector_.show(1);
    screen_.show();

    EXPECT_TRUE(screen_.shows("list of horns"));
}

TEST_F(Small_GearSelector, TheListIsGivenWhatIsTyped)
{
    screen_.click("Search gear");

    screen_.type("limit");

    EXPECT_EQ(search_, "limit");
}
