/**************************************************************************/
/* test_host_settings.cpp                                                 */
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
 * @file test_host_settings.cpp
 * @brief Checks that the settings survive being written and that a wrong file is refused.
 * @author Mustafa Garip & Sushi Systems
 */

#include <stdexcept>

#include <gtest/gtest.h>

#include "host_settings.hpp"

TEST(Small_HostSettings, TheSettingsReadBackAsTheyWereWritten)
{
    HostSettings settings;
    settings.look = "Hinoki";
    settings.extra_latency_ms = 3.5;
    settings.count_in_bars = 2;
    settings.device = DeviceChoice{"Some Driver", SushiDSP::ChannelSelection::Right,
                                   SushiDSP::ChannelSelection::Stereo};

    const HostSettings back = host_settings_from_json(host_settings_to_json(settings));

    EXPECT_EQ(back.look, "Hinoki");
    EXPECT_EQ(back.extra_latency_ms, 3.5);
    EXPECT_EQ(back.count_in_bars, 2u);
    ASSERT_TRUE(back.device.has_value());
    EXPECT_EQ(back.device->driver, "Some Driver");
    EXPECT_EQ(back.device->input, SushiDSP::ChannelSelection::Right);
    EXPECT_EQ(back.device->output, SushiDSP::ChannelSelection::Stereo);
}

TEST(Small_HostSettings, AFileWithoutADeviceRemembersNone)
{
    EXPECT_FALSE(host_settings_from_json(R"({"format_version": 1})").device.has_value());
}

TEST(Small_HostSettings, AFileOfANewerVersionIsRefused)
{
    EXPECT_THROW(host_settings_from_json(R"({"format_version": 3, "look": "Hinoki"})"),
                 std::runtime_error);
}

TEST(Small_HostSettings, TextThatIsNoSettingsFileIsRefused)
{
    EXPECT_THROW(host_settings_from_json("not json"), std::runtime_error);
    EXPECT_THROW(host_settings_from_json("{}"), std::runtime_error);
}

TEST(Small_HostSettings, AFileOfTheFirstVersionKeepsItsLookAndRecordsAsANewHostDoes)
{
    const HostSettings back =
        host_settings_from_json(R"({"format_version": 1, "look": "Hinoki"})");

    EXPECT_EQ(back.look, "Hinoki");
    EXPECT_EQ(back.extra_latency_ms, HostSettings().extra_latency_ms);
    EXPECT_EQ(back.count_in_bars, HostSettings().count_in_bars);
}
