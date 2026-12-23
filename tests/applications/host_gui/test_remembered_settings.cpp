/**************************************************************************/
/* test_remembered_settings.cpp                                           */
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
 * @file test_remembered_settings.cpp
 * @brief Checks when the settings file is read, written and left alone.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>

#include <gtest/gtest.h>

#include "remembered_settings.hpp"

namespace
{
    constexpr const char* K_PATH = "memory/settings.json";

    /// @brief Returns settings that name a look and nothing else.
    HostSettings with_look(const std::string& look)
    {
        HostSettings settings;
        settings.look = look;
        return settings;
    }

    /// @brief Holds the files the settings are kept in.
    class Small_RememberedSettings : public ::testing::Test
    {
        protected:
            SushiDSP::host::InMemoryTextFiles files_;
    };
} // namespace

TEST_F(Small_RememberedSettings, KeptSettingsAreThereForTheNextRun)
{
    RememberedSettings(K_PATH, files_).keep(with_look("Hinoki"));

    EXPECT_EQ(RememberedSettings(K_PATH, files_).settings().look, "Hinoki");
}

TEST_F(Small_RememberedSettings, SettingsThatDidNotChangeAreNotWritten)
{
    RememberedSettings memory(K_PATH, files_);

    memory.keep(HostSettings{});

    EXPECT_FALSE(files_.exists(K_PATH));
}

TEST_F(Small_RememberedSettings, AFileThatCannotBeReadStartsWithTheDefaults)
{
    files_.add(K_PATH, "not json");

    const RememberedSettings memory(K_PATH, files_);

    EXPECT_EQ(memory.settings().look, "");
    EXPECT_FALSE(memory.settings().device.has_value());
}

TEST_F(Small_RememberedSettings, AFileThatCannotBeWrittenStillKeepsTheSettingsForThisRun)
{
    files_.refuse_writing(K_PATH);
    RememberedSettings memory(K_PATH, files_);

    memory.keep(with_look("Hinoki"));

    EXPECT_EQ(memory.settings().look, "Hinoki");
}
