/**************************************************************************/
/* test_session_project.cpp                                               */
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
 * @file test_session_project.cpp
 * @brief Checks that a project is opened, saved and started anew.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "guarded_audio_files.hpp"
#include "session_file.hpp"
#include "session_project.hpp"

namespace
{
    constexpr const char* K_PATH = "memory/song.sdproject";
    constexpr const char* K_COPY = "memory/recovery.sdproject";
    constexpr const char* K_SHARED_TAKE = "//studio/takes/solo.wav";

    /// @brief Holds a session of two tracks and the project that keeps it.
    class Small_SessionProject : public TestSupport::RigProductsInMemoryFiles
    {
        protected:
            Small_SessionProject()
                : session_({48000.0, 64, 2}, catalogue(), files()),
                  keeper_(K_COPY, text_files()),
                  project_(session_, bounce_, keeper_, "", text_files())
            {
                std::string error;
                session_.add_track(error);
            }

            Session session_;
            SessionBounce bounce_;
            ProjectKeeper keeper_;
            SessionProject project_;
            std::string error_;
    };

    /// @brief Holds a session behind the guard, and a take on another computer.
    class Small_SessionProjectOnShares : public TestSupport::RigProductsInMemoryFiles
    {
        protected:
            Small_SessionProjectOnShares()
                : guard_(files()), session_({48000.0, 64, 2}, catalogue(), guard_),
                  keeper_(K_COPY, text_files()),
                  project_(session_, bounce_, keeper_, "", text_files())
            {
                files().add(K_SHARED_TAKE, 48000.0, {std::vector<float>(64, 0.5f)});
            }

            /// @brief Writes a project that plays the shared take and records beside it.
            std::string project_text()
            {
                Session source({48000.0, 64, 2}, catalogue(), files());
                source.timeline().place_clip(0, K_SHARED_TAKE, 0, error_);
                source.timeline().recorder().set_take_folder("//studio/takes");
                return session_to_json(source);
            }

            SushiDSP::host::GuardedAudioFiles guard_;
            Session session_;
            SessionBounce bounce_;
            ProjectKeeper keeper_;
            SessionProject project_;
            std::string error_;
    };
} // namespace

TEST_F(Small_SessionProject, AnOpenedProjectIsTheOneThatWasSaved)
{
    ASSERT_TRUE(project_.save(K_PATH, error_)) << error_;
    project_.start_new();
    ASSERT_EQ(session_.track_count(), 1u);

    ASSERT_TRUE(project_.open(K_PATH, error_)) << error_;

    EXPECT_EQ(session_.track_count(), 2u);
}

TEST_F(Small_SessionProject, AFileThatIsNoProjectIsRefusedAndTheSessionStays)
{
    text_files().add(K_PATH, "not json");

    EXPECT_FALSE(project_.open(K_PATH, error_));

    EXPECT_NE(error_, "");
    EXPECT_EQ(session_.track_count(), 2u);
}

TEST_F(Small_SessionProject, NoExportRunsBeforeOneIsStarted)
{
    EXPECT_FALSE(project_.exporting());
    EXPECT_FALSE(project_.take_export_result(error_));
}

TEST_F(Small_SessionProject, ANewProjectHasNothingUnsavedUntilItIsEdited)
{
    project_.start_new();
    EXPECT_FALSE(project_.has_unsaved_work());

    session_.add_track(error_);

    EXPECT_TRUE(project_.has_unsaved_work());
}

TEST_F(Small_SessionProject, SavingAndOpeningNameTheFileAndLeaveNothingUnsaved)
{
    ASSERT_TRUE(project_.save(K_PATH, error_)) << error_;
    EXPECT_EQ(project_.path(), K_PATH);
    EXPECT_FALSE(project_.has_unsaved_work());

    project_.start_new();
    EXPECT_EQ(project_.path(), "");
    ASSERT_TRUE(project_.open(K_PATH, error_)) << error_;

    EXPECT_EQ(project_.path(), K_PATH);
    EXPECT_FALSE(project_.has_unsaved_work());
}

TEST_F(Small_SessionProject, AFileThatCannotBeWrittenLeavesTheWorkUnsaved)
{
    text_files().refuse_writing(K_PATH);

    EXPECT_FALSE(project_.save(K_PATH, error_));

    EXPECT_NE(error_, "");
    EXPECT_TRUE(project_.has_unsaved_work());
}

TEST_F(Small_SessionProject, WhatTheLastRunLeftComesBackUnsaved)
{
    text_files().add(K_COPY, session_to_json(session_));
    ProjectKeeper keeper(K_COPY, text_files());
    SessionProject project(session_, bounce_, keeper, "", text_files());
    new_project(session_);
    ASSERT_TRUE(project.was_left_behind());

    ASSERT_TRUE(project.bring_back(error_)) << error_;

    EXPECT_EQ(session_.track_count(), 2u);
    EXPECT_TRUE(project.has_unsaved_work());
    EXPECT_FALSE(project.was_left_behind());
}

TEST_F(Small_SessionProject, ANewTracksRigReadsTheSessionsFiles)
{
    files().add("memory/cabinet.wav", 48000.0, {{1.0f, 0.5f}});
    RigController& rig = session_.rig(1);
    const RigController::SlotId cabinet = rig.add_node("sushidsp.cabinet");

    EXPECT_TRUE(
        rig.set_cabinet_design(cabinet, SushiDSP::cabinet_of("memory/cabinet.wav"), error_))
        << error_;
}

TEST_F(Small_SessionProjectOnShares, AProjectOfThisComputerOpensNoFileOnAnother)
{
    text_files().add(K_PATH, project_text());

    ASSERT_TRUE(project_.open(K_PATH, error_)) << error_;

    EXPECT_EQ(session_.timeline().clip(0, 0).path, K_SHARED_TAKE);
    EXPECT_EQ(session_.timeline().take(K_SHARED_TAKE)->state, TakeState::Missing);
    EXPECT_EQ(session_.timeline().recorder().take_folder(), "");
}

TEST_F(Small_SessionProjectOnShares, AProjectOpenedFromAShareReadsWhatItKeepsThere)
{
    text_files().add("//studio/songs/song.sdproject", project_text());

    ASSERT_TRUE(project_.open("//studio/songs/song.sdproject", error_)) << error_;

    EXPECT_EQ(session_.timeline().take(K_SHARED_TAKE)->state, TakeState::Ready);
    EXPECT_EQ(session_.timeline().recorder().take_folder(), "//studio/takes");
}

TEST_F(Small_SessionProjectOnShares, ATakeAPersonPlacesFromAShareIsRead)
{
    EXPECT_TRUE(session_.timeline().place_clip(0, K_SHARED_TAKE, 0, error_)) << error_;
}
