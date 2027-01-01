/**************************************************************************/
/* test_settings_panel.cpp                                                */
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
 * @file test_settings_panel.cpp
 * @brief Checks what the settings show, wear and remember.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/settings_panel.hpp"
#include "ui/theme.hpp"

namespace
{
    constexpr const char* K_PATH = "memory/settings.json";

    /// @brief Holds the settings of a run, the file they are kept in and the device asked for.
    class Small_SettingsPanel : public ::testing::Test
    {
        protected:
            ~Small_SettingsPanel() override
            {
                ui::set_theme(ui::ThemeKind::Dark);
            }

            /// @brief Reads the settings as the next run does.
            ui::SettingsPanel next_run()
            {
                return ui::SettingsPanel({"First Driver", "Second Driver"}, K_PATH, files_);
            }

            SushiDSP::host::InMemoryTextFiles files_;
            ui::SettingsPanel panel_ = next_run();
            std::optional<DeviceChoice> asked_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas&)
                {
                    if (const std::optional<DeviceChoice> device = panel_.draw())
                    {
                        asked_ = device;
                    }
                }};
    };
} // namespace

TEST_F(Small_SettingsPanel, TheChosenDeviceIsAskedForAndTheWindowStaysOpenUntilItPlays)
{
    screen_.click("Second Driver");

    screen_.click("Connect");

    ASSERT_TRUE(asked_.has_value());
    EXPECT_EQ(asked_->driver, "Second Driver");
    EXPECT_TRUE(panel_.open());
}

TEST_F(Small_SettingsPanel, ADeviceThatOpenedClosesTheWindow)
{
    panel_.accept(DeviceChoice{});

    EXPECT_FALSE(panel_.open());
}

TEST_F(Small_SettingsPanel, WhyADeviceDidNotOpenIsShownUntilOneDoes)
{
    panel_.refuse("no answer");
    screen_.show();
    const bool shown = screen_.shows("no answer");

    panel_.accept(DeviceChoice{});
    panel_.open() = true;
    screen_.show();

    EXPECT_TRUE(shown);
    EXPECT_FALSE(screen_.shows("no answer"));
}

TEST_F(Small_SettingsPanel, ARunWithoutALastDeviceAsksForNone)
{
    EXPECT_FALSE(panel_.take_first_device().has_value());
}

TEST_F(Small_SettingsPanel, TheNextRunAsksOnceForTheDeviceThatOpened)
{
    DeviceChoice device;
    device.driver = "Second Driver";
    panel_.accept(device);
    panel_.keep(std::nullopt);
    ui::SettingsPanel next = next_run();

    const std::optional<DeviceChoice> first = next.take_first_device();
    const std::optional<DeviceChoice> second = next.take_first_device();

    ASSERT_TRUE(first.has_value());
    EXPECT_EQ(first->driver, "Second Driver");
    EXPECT_FALSE(second.has_value());
}

TEST_F(Small_SettingsPanel, TheNextRunWearsTheLookOfThisOne)
{
    ui::set_theme(ui::ThemeKind::Light);
    panel_.keep(std::nullopt);
    ui::set_theme(ui::ThemeKind::Dark);

    next_run();

    EXPECT_EQ(ui::theme(), ui::ThemeKind::Light);
}

TEST_F(Small_SettingsPanel, ALegacyHinokiLookOpensAsLight)
{
    std::string error;
    ASSERT_TRUE(files_.write(K_PATH, R"({"format_version": 2, "look": "Hinoki"})", error)) << error;

    next_run();

    EXPECT_EQ(ui::theme(), ui::ThemeKind::Light);
}

TEST_F(Small_SettingsPanel, TheCountInStaysWhileNoSessionKnowsIt)
{
    panel_.keep(2);

    panel_.keep(std::nullopt);

    EXPECT_EQ(panel_.settings().count_in_bars, 2u);
}
