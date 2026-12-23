/**************************************************************************/
/* test_file_dialog.cpp                                                   */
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
 * @file test_file_dialog.cpp
 * @brief Tests how FileDialog gives a file back.
 * @author Mustafa Garip & Sushi Systems
 */

#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <system_error>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/file_dialog.hpp"

namespace
{
    /// @brief Holds a dialog over a folder with one song in it, and removes the folder after.
    class Medium_FileDialog : public ::testing::Test
    {
        protected:
            Medium_FileDialog()
                : root_(std::filesystem::path(::testing::TempDir()) / "sushidsp_file_dialog")
            {
                std::filesystem::create_directories(root_);
                std::ofstream(root_ / "riff.wav") << "RIFF";
            }

            ~Medium_FileDialog() override
            {
                std::error_code ignored;
                std::filesystem::remove_all(root_, ignored);
            }

            /// @brief Opens the dialog for a new file of a name, or for one that is there.
            void open(const std::string& name, bool is_new)
            {
                dialog_.open({"Pick a file", "Take it", root_.string(), {".wav"}, name, is_new});
                screen_.show();
            }

            /// @brief Returns the file chosen, or an empty path.
            std::filesystem::path chosen() const
            {
                return {chosen_.value_or("")};
            }

            std::filesystem::path root_;
            std::optional<std::string> chosen_;
            ui::FileDialog dialog_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas&)
                {
                    const std::optional<std::string> file = dialog_.draw();
                    chosen_ = file.has_value() ? file : chosen_;
                }};
    };
} // namespace

TEST_F(Medium_FileDialog, AClickedFileIsChosenAndClosesTheWindow)
{
    open("", false);

    screen_.click("riff.wav");

    EXPECT_EQ(chosen(), root_ / "riff.wav");
    EXPECT_FALSE(dialog_.is_open());
}

TEST_F(Medium_FileDialog, ANewFileGetsItsExtension)
{
    open("solo", true);

    screen_.click("Take it");

    EXPECT_EQ(chosen(), root_ / "solo.wav");
}

TEST_F(Medium_FileDialog, AFileThatIsThereIsReplacedOnlyAfterAQuestion)
{
    open("riff", true);

    screen_.click("Take it");
    const bool chosen_at_once = chosen_.has_value();
    screen_.click("Replace it");

    EXPECT_FALSE(chosen_at_once);
    EXPECT_EQ(chosen(), root_ / "riff.wav");
}

TEST_F(Medium_FileDialog, KeepingAFileLeavesTheWindowOpen)
{
    open("riff", true);
    screen_.click("Take it");

    screen_.click("Keep it");

    EXPECT_FALSE(chosen_.has_value());
    EXPECT_TRUE(dialog_.is_open());
}

TEST_F(Medium_FileDialog, AClickOnAFileOffersItsNameForTheNewOne)
{
    open("solo", true);

    screen_.click("riff.wav");
    screen_.click("Take it");

    EXPECT_TRUE(screen_.shows("riff.wav is there already."));
}
