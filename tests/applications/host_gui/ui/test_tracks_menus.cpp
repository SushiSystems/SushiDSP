/**************************************************************************/
/* test_tracks_menus.cpp                                                  */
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
 * @file test_tracks_menus.cpp
 * @brief Tests the menus of the tracks page.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <optional>
#include <set>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "ui/tracks_menus.hpp"

namespace
{
    using ui::Command;
    using ui::TracksMenu;

    /// @brief Holds an open menu over a session of two tracks and notes what is chosen in it.
    class Small_TracksMenus : public TestSupport::TracksPage
    {
        protected:
            /// @brief Opens a menu.
            void open(TracksMenu menu)
            {
                menu_ = menu;
                opens_ = true;
                screen_.show();
            }

            /// @brief Draws the open menu.
            void draw()
            {
                if (opens_)
                {
                    ImGui::OpenPopup("menu");
                    opens_ = false;
                }
                if (ImGui::BeginPopup("menu"))
                {
                    const std::optional<Command> chosen =
                        ui::draw_menu_items(menu_, desks(), state_);
                    chosen_ = chosen.has_value() ? chosen : chosen_;
                    ImGui::EndPopup();
                }
            }

            TracksMenu menu_ = TracksMenu::File;
            bool opens_ = false;
            std::optional<Command> chosen_;
            ui::TracksState state_;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas&)
                                                {
                                                    draw();
                                                }};
    };

    /// @brief Adds the commands of a menu to a set.
    void add_commands(std::set<Command>& commands, TracksMenu menu)
    {
        for (const std::vector<Command>& group : ui::commands_of(menu))
        {
            commands.insert(group.begin(), group.end());
        }
    }
} // namespace

TEST(Small_TracksMenuLists, EveryMenuHasTheTitleOfItsName)
{
    EXPECT_STREQ(ui::title_of(TracksMenu::File), "File");
    EXPECT_STREQ(ui::title_of(TracksMenu::Edit), "Edit");
    EXPECT_STREQ(ui::title_of(TracksMenu::View), "View");
    EXPECT_STREQ(ui::title_of(TracksMenu::Track), "Track");
    EXPECT_STREQ(ui::title_of(TracksMenu::Transport), "Transport");
    EXPECT_STREQ(ui::title_of(TracksMenu::Options), "Options");
    EXPECT_STREQ(ui::title_of(TracksMenu::Clip), "Clip");
    EXPECT_STREQ(ui::title_of(TracksMenu::Lane), "Lane");
}

TEST(Small_TracksMenuLists, TheBarReachesEveryCommand)
{
    std::set<Command> reached;
    for (const TracksMenu menu : ui::K_BAR_MENUS)
    {
        add_commands(reached, menu);
    }

    EXPECT_EQ(reached.size(), ui::K_COMMAND_COUNT);
}

TEST_F(Small_TracksMenus, AnEntryAsksForItsCommand)
{
    open(TracksMenu::File);

    screen_.click("Save as...");

    EXPECT_EQ(chosen_, std::optional<Command>(Command::SaveAs));
}

TEST_F(Small_TracksMenus, AnEntryShowsItsKey)
{
    open(TracksMenu::Edit);

    EXPECT_TRUE(screen_.shows("Ctrl+D"));
}

TEST_F(Small_TracksMenus, AnEntryThatWouldDoNothingIsNotChosen)
{
    open(TracksMenu::Clip);

    screen_.click("Duplicate");

    EXPECT_FALSE(chosen_.has_value());
}
