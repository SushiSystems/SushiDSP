/**************************************************************************/
/* test_project_files.cpp                                                 */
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
 * @file test_project_files.cpp
 * @brief Tests the questions around opening, saving and closing a project.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/recorded_project.hpp"
#include "ui/project_files.hpp"

namespace
{
    /// @brief Holds the windows over a project that notes what is asked of it.
    class Medium_ProjectFiles : public ::testing::Test
    {
        protected:
            TestSupport::RecordedProject project_;
            ui::Notice notice_;
            ui::ProjectFiles files_{"no such folder"};
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    files_.draw(project_, notice_);
                    notice_.draw(canvas, {720.0f, 80.0f}, 900.0f);
                }};
    };
} // namespace

TEST_F(Medium_ProjectFiles, ANewProjectStartsAtOnceWhenNothingIsUnsaved)
{
    files_.start_new(project_);

    EXPECT_EQ(project_.started, 1);
}

TEST_F(Medium_ProjectFiles, UnsavedWorkIsAskedAboutBeforeItIsLost)
{
    project_.is_unsaved = true;
    files_.start_new(project_);
    screen_.show();
    const int before_the_answer = project_.started;

    screen_.click("Don't save");

    EXPECT_EQ(before_the_answer, 0);
    EXPECT_EQ(project_.started, 1);
    EXPECT_EQ(project_.saved, "");
}

TEST_F(Medium_ProjectFiles, CancelKeepsTheProgramOpen)
{
    project_.is_unsaved = true;
    files_.close(project_);
    screen_.show();

    screen_.click("Cancel");

    EXPECT_FALSE(files_.is_closed());
}

TEST_F(Medium_ProjectFiles, SavingOnTheWayOutSavesAndCloses)
{
    project_.is_unsaved = true;
    project_.file = "songs/one.sdproject";
    files_.close(project_);
    screen_.show();

    screen_.click("Save");

    EXPECT_EQ(project_.saved, "songs/one.sdproject");
    EXPECT_TRUE(files_.is_closed());
}

TEST_F(Medium_ProjectFiles, ASaveThatFailsOnTheWayOutKeepsTheProgramOpen)
{
    project_.is_unsaved = true;
    project_.file = "songs/one.sdproject";
    project_.refusal = "the disk is full";
    files_.close(project_);
    screen_.show();

    screen_.click("Save");

    EXPECT_FALSE(files_.is_closed());
    EXPECT_TRUE(screen_.shows("the disk is full"));
}

TEST_F(Medium_ProjectFiles, AProjectWithoutAFileIsSavedToTheOneAskedFor)
{
    files_.save(project_, notice_);
    screen_.show();

    screen_.click("Save");

    EXPECT_EQ(project_.saved, "no such folder/project.sdproject");
    EXPECT_TRUE(screen_.shows("Saved project.sdproject"));
}

TEST_F(Medium_ProjectFiles, WorkTheLastRunLeftIsOfferedAndBroughtBack)
{
    project_.is_left_behind = true;
    screen_.show();

    screen_.click("Bring it back");

    EXPECT_EQ(project_.brought_back, 1);
    EXPECT_EQ(project_.dropped, 0);
}

TEST_F(Medium_ProjectFiles, WorkTheLastRunLeftCanBeThrownAway)
{
    project_.is_left_behind = true;
    screen_.show();

    screen_.click("Throw it away");

    EXPECT_EQ(project_.dropped, 1);
}

TEST_F(Medium_ProjectFiles, AnExportAsksForItsFormatAndThenForItsFile)
{
    files_.export_mix(project_);
    screen_.show();
    screen_.click("WAV, 32-bit float");
    screen_.click("Choose the file");

    screen_.click("Export");

    EXPECT_EQ(project_.exported.path, "no such folder/project.wav");
    EXPECT_EQ(project_.exported.format, BounceFormat::Wav32Float);
}

TEST_F(Medium_ProjectFiles, AnExportOffersAnMp3WhenOneCanBeWritten)
{
    files_.export_mix(project_);

    screen_.show();

    EXPECT_TRUE(screen_.shows("MP3, 320 kbit/s"));
}

TEST_F(Medium_ProjectFiles, AnExportOffersNoMp3WhenNoneCanBeWritten)
{
    project_.writes_mp3 = false;
    files_.export_mix(project_);

    screen_.show();

    EXPECT_FALSE(screen_.shows("MP3, 320 kbit/s"));
    EXPECT_TRUE(screen_.shows("WAV, 16-bit"));
}

TEST_F(Medium_ProjectFiles, AnExportThatFailedSaysWhy)
{
    project_.result = "the disk is full";

    screen_.show();

    EXPECT_TRUE(screen_.shows("The export failed: the disk is full"));
}
