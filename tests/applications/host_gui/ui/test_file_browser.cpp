/**************************************************************************/
/* test_file_browser.cpp                                                  */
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
 * @file test_file_browser.cpp
 * @brief Checks how the browser walks through folders and picks a file.
 * @author Mustafa Garip & Sushi Systems
 */

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <system_error>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/file_browser.hpp"

namespace
{
    /// @brief Holds a folder with a file and a folder in it, and removes them after the case.
    class Medium_FileBrowser : public ::testing::Test
    {
        protected:
            Medium_FileBrowser()
                : root_(std::filesystem::path(::testing::TempDir()) / "sushidsp_file_browser"),
                  directory_(root_.string())
            {
                std::filesystem::create_directories(root_ / "rooms");
                std::ofstream(root_ / "open_back.wav") << "RIFF";
                std::ofstream(root_ / "notes.txt") << "none";
            }

            ~Medium_FileBrowser() override
            {
                std::error_code ignored;
                std::filesystem::remove_all(root_, ignored);
            }

            std::filesystem::path root_;
            std::string directory_;
            std::optional<std::string> picked_;
    };
} // namespace

TEST_F(Medium_FileBrowser, AClickedFileIsPickedWithItsWholePath)
{
    TestSupport::InMemoryScreen screen(
        [this](const ui::Canvas&)
        {
            if (const auto file = ui::FileBrowser("browser", directory_, ".wav"))
            {
                picked_ = file;
            }
        });

    screen.click("open_back.wav");

    EXPECT_EQ(picked_, (root_ / "open_back.wav").string());
}

TEST_F(Medium_FileBrowser, FilesOfAnotherKindAreNotListed)
{
    const TestSupport::InMemoryScreen screen(
        [this](const ui::Canvas&)
        {
            ui::FileBrowser("browser", directory_, ".wav");
        });

    EXPECT_FALSE(screen.shows("notes.txt"));
}

TEST_F(Medium_FileBrowser, AClickedFolderIsEnteredAndTheFirstRowLeadsBack)
{
    TestSupport::InMemoryScreen screen(
        [this](const ui::Canvas&)
        {
            ui::FileBrowser("browser", directory_, ".wav");
        });

    screen.click("rooms/");
    const std::string inside = directory_;
    screen.click("..");

    EXPECT_EQ(inside, (root_ / "rooms").string());
    EXPECT_EQ(directory_, root_.string());
}

TEST_F(Medium_FileBrowser, AboveADriveStandTheRootsAndOneIsEntered)
{
    const std::string root = root_.root_path().generic_string();
    directory_ = root;
    TestSupport::InMemoryScreen screen(
        [this](const ui::Canvas&)
        {
            ui::FileBrowser("browser", directory_, ".wav");
        });

    screen.click("..");
    const std::string above = directory_;
    screen.click(root);

    EXPECT_EQ(above, "");
    EXPECT_EQ(directory_, root);
}

TEST(Small_TakeFile, OnlyWaveAndMp3FilesAreTakes)
{
    EXPECT_TRUE(ui::is_take_file("a/take.wav"));
    EXPECT_TRUE(ui::is_take_file("a/SONG.MP3"));
    EXPECT_FALSE(ui::is_take_file("a/rig.json"));
    EXPECT_FALSE(ui::is_take_file("wav"));
}
