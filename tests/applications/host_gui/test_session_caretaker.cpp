/**************************************************************************/
/* test_session_caretaker.cpp                                             */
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
 * @file test_session_caretaker.cpp
 * @brief Checks what looks after the session on show.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/log_capture/log_capture.hpp>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "session.hpp"
#include "session_caretaker.hpp"
#include "session_file.hpp"

namespace
{
    constexpr const char* K_COPY = "memory/recovery.sdproject";
    constexpr const char* K_PATH = "memory/song.sdproject";

    /// @brief Names the folders of a run; no file stands in any of them.
    HostFolders folders()
    {
        HostFolders folders;
        folders.hrtf = "no such folder/none.sofa";
        folders.takes = "memory/takes";
        folders.frozen = "memory/frozen";
        folders.recovery = K_COPY;
        return folders;
    }

    /// @brief Holds a session and what looks after it.
    class Small_SessionCaretaker : public TestSupport::RigProductsInMemoryFiles
    {
        protected:
            Small_SessionCaretaker()
                : session_({48000.0, 64, 2}, catalogue(), files()),
                  caretaker_(folders(), text_files())
            {

            }

            /// @brief Hands the session over with two bars of count-in, its one warning unheard.
            void take_over(Session& session)
            {
                const SushiDSP::LogCapture capture;
                caretaker_.take_over(session, 2);
            }

            Session session_;
            SessionCaretaker caretaker_;
            std::string error_;
    };

    /// @brief Holds the same for the case that records, since a recorder drains its rings on a
    /// thread.
    class Medium_SessionCaretaker : public Small_SessionCaretaker
    {
    };
} // namespace

TEST_F(Small_SessionCaretaker, ASessionTakenOverCountsInAsTheSettingsSay)
{
    take_over(session_);

    EXPECT_EQ(session_.timeline().recorder().count_in_bars(), 2u);
    EXPECT_EQ(caretaker_.poll(0.0), "");
}

TEST_F(Medium_SessionCaretaker, ATakeGoesIntoTheFolderOfTheHost)
{
    take_over(session_);
    SessionRecorder& recorder = session_.timeline().recorder();
    recorder.set_count_in_bars(0);
    const std::vector<float> samples(64, 0.5f);
    const float* const heard[2] = {samples.data(), samples.data()};

    ASSERT_TRUE(recorder.arm_recording("solo", error_)) << error_;
    recorder.write(heard, samples.data(), 64, true);
    session_.timeline().transport().advance(64);
    recorder.stop_recording(&error_);

    const std::vector<ClipPlacement>& clips = session_.timeline().arrangement().lanes[0].clips;
    ASSERT_EQ(clips.size(), 1u) << error_;
    EXPECT_EQ(clips[0].path, "memory/takes/solo-dry.wav");
}

TEST_F(Small_SessionCaretaker, MissingEarsAreNamedInOneWarning)
{
    const SushiDSP::LogCapture capture;

    caretaker_.take_over(session_, 0);

    ASSERT_FALSE(capture.lines().empty());
    EXPECT_NE(capture.lines().back().message.find("no bundled HRTF set"), std::string::npos);
}

TEST_F(Small_SessionCaretaker, ANewProjectHasNothingUnsaved)
{
    take_over(session_);
    const bool unsaved_at_first = caretaker_.project().has_unsaved_work();

    caretaker_.begin_project();

    EXPECT_TRUE(unsaved_at_first);
    EXPECT_FALSE(caretaker_.project().has_unsaved_work());
}

TEST_F(Small_SessionCaretaker, SavedWorkIsStillSavedAtTheRateOfTheNextDevice)
{
    take_over(session_);
    ASSERT_TRUE(caretaker_.project().save(K_PATH, error_)) << error_;
    Session next({44100.0, 64, 2}, catalogue(), files());

    caretaker_.let_go();
    take_over(next);

    EXPECT_EQ(caretaker_.project().path(), K_PATH);
    EXPECT_FALSE(caretaker_.project().has_unsaved_work());
}

TEST_F(Small_SessionCaretaker, SavedWorkIsStillSavedAfterADeviceThatDidNotOpen)
{
    take_over(session_);
    ASSERT_TRUE(caretaker_.project().save(K_PATH, error_)) << error_;
    Session next({44100.0, 64, 2}, catalogue(), files());

    // The device between the two never gave a session.
    caretaker_.let_go();
    caretaker_.let_go();
    take_over(next);

    EXPECT_FALSE(caretaker_.project().has_unsaved_work());
}

TEST_F(Small_SessionCaretaker, UnsavedWorkIsStillUnsavedAfterAnotherDeviceOpens)
{
    take_over(session_);
    caretaker_.begin_project();
    session_.add_track(error_);
    Session next({44100.0, 64, 2}, catalogue(), files());

    caretaker_.let_go();
    take_over(next);

    EXPECT_TRUE(caretaker_.project().has_unsaved_work());
}

TEST_F(Small_SessionCaretaker, UnsavedWorkIsCopiedWhileTheProgramRunsAndTheCopyGoesWithIt)
{
    take_over(session_);
    caretaker_.begin_project();
    session_.add_track(error_);

    caretaker_.poll(ProjectKeeper::K_PERIOD_SECONDS + 1.0);
    const bool copied = text_files().exists(K_COPY);
    caretaker_.close();

    EXPECT_TRUE(copied);
    EXPECT_FALSE(text_files().exists(K_COPY));
}

TEST_F(Small_SessionCaretaker, ThePresetsAreThoseOfTheSelectedTrackAndGoToTheHostsFiles)
{
    take_over(session_);
    session_.add_track(error_);
    session_.select(1);

    ASSERT_TRUE(caretaker_.presets().save("memory/clean.json", error_)) << error_;

    EXPECT_TRUE(text_files().exists("memory/clean.json"));
    EXPECT_EQ(session_.preset_path(1), "memory/clean.json");
}
