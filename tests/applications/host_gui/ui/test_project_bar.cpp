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
 * @brief Tests the buttons of the tracks page's top bar.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/held_arrangement.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/recorded_project.hpp"
#include "ui/project_bar.hpp"

namespace
{
    using ui::Command;

    /// @brief Holds the middles of the switches, whose captions the test font is too wide for.
    constexpr ui::Vec2 K_SNAP{605.0f, 22.0f};
    constexpr ui::Vec2 K_TRIPLETS{668.0f, 22.0f};
    constexpr ui::Vec2 K_FOLLOW{735.0f, 22.0f};

    /// @brief Holds the bar and notes the last command it asked for.
    class Small_ProjectBar : public ::testing::Test
    {
        protected:
            TestSupport::RecordedProject project_;
            TestSupport::HeldArrangement clips_;
            ui::TracksState state_;
            std::optional<Command> asked_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    const std::optional<Command> command =
                        ui::draw_project_bar(canvas, 1440.0f, project_, clips_, state_);
                    asked_ = command.has_value() ? command : asked_;
                }};
    };
} // namespace

TEST_F(Small_ProjectBar, TheMenuOpensAProject)
{
    screen_.click(ui::Vec2{50.0f, 22.0f});

    screen_.click("Open...");

    EXPECT_EQ(asked_, std::optional<Command>(Command::Open));
}

TEST_F(Small_ProjectBar, AButtonAsksForItsCommand)
{
    screen_.click("Export");

    EXPECT_EQ(asked_, std::optional<Command>(Command::Export));
}

TEST_F(Small_ProjectBar, TheSwitchesChangeTheLook)
{
    screen_.click(K_SNAP);
    screen_.click(K_TRIPLETS);
    screen_.click(K_FOLLOW);
    screen_.click("Master");

    EXPECT_FALSE(state_.look.is_snapping);
    EXPECT_EQ(state_.look.feel, ui::GridFeel::Triplet);
    EXPECT_FALSE(state_.look.is_following);
    EXPECT_FALSE(state_.has_master);
}

TEST_F(Small_ProjectBar, TheProjectCarriesTheNameOfItsFile)
{
    const bool has_none = screen_.shows("Not saved yet");
    project_.file = "songs/evening.sdproject";

    screen_.show();

    EXPECT_TRUE(has_none);
    EXPECT_TRUE(screen_.shows("evening"));
}

TEST_F(Small_ProjectBar, ARunningExportStandsInPlaceOfItsButton)
{
    project_.is_exporting = true;
    screen_.show();

    screen_.click("Exporting");

    EXPECT_FALSE(asked_.has_value());
}
