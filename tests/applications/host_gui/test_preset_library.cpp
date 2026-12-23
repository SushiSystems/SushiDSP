/**************************************************************************/
/* test_preset_library.cpp                                                */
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
 * @file test_preset_library.cpp
 * @brief Checks the presets a folder offers and how the arrows step through them.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "preset_library.hpp"
#include "ui/directory_listing.hpp"

namespace
{
    /// @brief Holds a folder of three presets, a text file and a folder.
    class Small_PresetLibrary : public ::testing::Test
    {
        protected:
            Small_PresetLibrary()
            {
                source_.add_directory("presets", {{"Lead.json", false},
                                                  {"Clean.json", false},
                                                  {"notes.txt", false},
                                                  {"Old.json", true},
                                                  {"Rhythm.json", false}});
            }

            ui::InMemoryDirectorySource source_;
    };
} // namespace

TEST_F(Small_PresetLibrary, TheNamesAreThePresetFilesInAlphabeticalOrder)
{
    const PresetLibrary library("presets", source_);

    EXPECT_EQ(library.names(), (std::vector<std::string>{"Clean", "Lead", "Rhythm"}));
}

TEST_F(Small_PresetLibrary, AFolderThatDoesNotExistOffersNothing)
{
    const PresetLibrary library("missing", source_);

    EXPECT_TRUE(library.names().empty());
    EXPECT_FALSE(library.neighbour("", 1).has_value());
}

TEST_F(Small_PresetLibrary, SteppingPastEitherEndWrapsAround)
{
    const PresetLibrary library("presets", source_);

    EXPECT_EQ(library.neighbour("Rhythm", 1), "Clean");
    EXPECT_EQ(library.neighbour("Clean", -1), "Rhythm");
}

TEST_F(Small_PresetLibrary, SteppingFromNoPresetStartsAtTheNearEnd)
{
    const PresetLibrary library("presets", source_);

    EXPECT_EQ(library.neighbour("", 1), "Clean");
    EXPECT_EQ(library.neighbour("", -1), "Rhythm");
}

TEST_F(Small_PresetLibrary, APresetsPathIsItsNameInTheFolder)
{
    const PresetLibrary library("presets", source_);

    EXPECT_EQ(library.path_of("Lead"), "presets/Lead.json");
}

TEST(Small_PresetName, ANameThatIsNoFileNameIsRefused)
{
    EXPECT_NE(PresetLibrary::refusal_of(""), "");
    EXPECT_NE(PresetLibrary::refusal_of("../Lead"), "");
    EXPECT_EQ(PresetLibrary::refusal_of("Lead 2"), "");
}
