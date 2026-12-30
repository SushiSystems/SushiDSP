/**************************************************************************/
/* test_project_bar.cpp                                                   */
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
 * @file test_project_bar.cpp
 * @brief Tests the bar with the menus of the tracks page.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/recorded_project.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "ui/project_bar.hpp"

namespace
{
    using ui::Command;

    /// @brief Holds the bar over a project of notes and keeps the last command it asked for.
    class Small_ProjectBar : public TestSupport::TracksPage
    {
        protected:
            /// @brief Draws the bar.
            void draw(const ui::Canvas& canvas)
            {
                const ui::TracksDesks page = desks();
                const std::optional<Command> command = ui::draw_project_bar(
                    canvas, 1440.0f,
                    {page.tracks, page.lanes, page.clips, page.tape, page.takes, page.master,
                     page.freezer, recorded_, page.files, page.controls, page.notice, page.page},
                    state_);
                asked_ = command.has_value() ? command : asked_;
            }

            TestSupport::RecordedProject recorded_;
            ui::TracksState state_;
            std::optional<Command> asked_;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    draw(canvas);
                                                }};
    };
} // namespace

TEST_F(Small_ProjectBar, TheMenusStandInTheUsualOrder)
{
    EXPECT_TRUE(screen_.shows("File Edit View Track"));
    EXPECT_LT(screen_.place_of("Track").x, screen_.place_of("Tran").x);
    EXPECT_LT(screen_.place_of("Tran").x, screen_.place_of("Opt").x);
}

TEST_F(Small_ProjectBar, AMenuAsksForWhatIsChosenInIt)
{
    screen_.click("File");

    screen_.click("Open...");

    EXPECT_EQ(asked_, std::optional<Command>(Command::Open));
}

TEST_F(Small_ProjectBar, AnOpenMenuMovesOnWithThePointer)
{
    const ui::Vec2 edit = screen_.place_of("Edit");
    screen_.click("File");

    screen_.point(edit);
    screen_.show();

    EXPECT_FALSE(screen_.shows("Export the mix..."));
    EXPECT_TRUE(screen_.shows("Select every clip"));
}

TEST_F(Small_ProjectBar, AButtonAsksForItsCommand)
{
    screen_.click("Snap");

    EXPECT_EQ(asked_, std::optional<Command>(Command::Snap));
}

TEST_F(Small_ProjectBar, AButtonThatWouldDoNothingAsksForNothing)
{
    // The first button at the right end undoes, and nothing was edited.
    screen_.click(ui::Vec2{1440.0f - 392.0f + 17.0f, 22.0f});

    EXPECT_FALSE(asked_.has_value());
}

TEST_F(Small_ProjectBar, TheProjectCarriesTheNameOfItsFile)
{
    const bool has_none = screen_.shows("Not saved yet");
    recorded_.file = "songs/evening.sdproject";

    screen_.show();

    EXPECT_TRUE(has_none);
    EXPECT_TRUE(screen_.shows("evening"));
}

TEST_F(Small_ProjectBar, ARunningExportIsShown)
{
    const bool shown_before = screen_.shows("Exporting");
    recorded_.is_exporting = true;

    screen_.show();

    EXPECT_FALSE(shown_before);
    EXPECT_TRUE(screen_.shows("Exporting"));
}
