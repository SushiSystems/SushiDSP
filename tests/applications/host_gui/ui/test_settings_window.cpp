/**************************************************************************/
/* test_settings_window.cpp                                               */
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
 * @file test_settings_window.cpp
 * @brief Checks what the settings window chooses.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/settings_window.hpp"

namespace
{
    /// @brief Holds the window over a list of two drivers.
    class Small_SettingsWindow : public ::testing::Test
    {
        protected:
            /// @brief Builds the settings a run remembers: two milliseconds of hidden delay.
            static HostSettings remembered()
            {
                HostSettings settings;
                settings.extra_latency_ms = 2.0;
                return settings;
            }

            ui::SettingsWindow window_{{"First Driver", "Second Driver"}, remembered()};
            bool open_ = true;
            int connects_ = 0;
            std::string problem_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas&)
                {
                    connects_ += window_.draw(open_, problem_) ? 1 : 0;
                }};
    };
} // namespace

TEST_F(Small_SettingsWindow, AClickedDriverIsTheChoice)
{
    screen_.click("Second Driver");

    EXPECT_EQ(window_.choice().driver, "Second Driver");
}

TEST_F(Small_SettingsWindow, AskingToConnectIsReportedOnce)
{
    screen_.click("Connect");

    EXPECT_EQ(connects_, 1);
}

TEST_F(Small_SettingsWindow, ItAsksForNoLook)
{
    EXPECT_FALSE(screen_.shows("Hinoki"));
}

TEST_F(Small_SettingsWindow, WhatWentWrongIsShown)
{
    problem_ = "no answer";

    screen_.show();

    EXPECT_TRUE(screen_.shows("no answer"));
}

TEST_F(Small_SettingsWindow, AClosedWindowIsNotDrawn)
{
    open_ = false;

    screen_.show();

    EXPECT_FALSE(screen_.shows("Connect"));
}

TEST_F(Small_SettingsWindow, TheRememberedDelayStandsInItsField)
{
    EXPECT_EQ(window_.extra_latency_ms(), 2.0);
    EXPECT_TRUE(screen_.shows("2.0"));
}

TEST_F(Small_SettingsWindow, ADoubleClickTypesTheWholeDelayAnew)
{
    ui::Vec2 fraction = screen_.place_of("2.0");
    fraction.x += 8.0f;

    screen_.double_click(fraction);
    screen_.type("7.5");
    screen_.press(ImGuiKey_Enter);

    EXPECT_NEAR(window_.extra_latency_ms(), 7.5, 1e-6);
}
