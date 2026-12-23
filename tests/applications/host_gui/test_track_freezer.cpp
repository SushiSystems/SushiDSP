/**************************************************************************/
/* test_track_freezer.cpp                                                 */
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
 * @file test_track_freezer.cpp
 * @brief Tests how TrackFreezer freezes and thaws a track.
 * @author Mustafa Garip & Sushi Systems
 */

#include <chrono>
#include <cstddef>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "applications/host_gui/rig_steps.hpp"
#include "session.hpp"
#include "track_freezer.hpp"

namespace
{
    /// @brief Holds a session whose first track plays a clip of a tenth of a second.
    class Medium_TrackFreezer : public TestSupport::RigProductsInMemoryFiles
    {
        protected:
            Medium_TrackFreezer()
                : session_({48000.0, 64, 2}, catalogue(), files()),
                  freezer_(session_, "memory/frozen", "", files())
            {
                session_.add_track(error_);
                session_.timeline().place_clip(
                    0, add_wav("riff.wav", std::vector<float>(4800, 0.25f), 48000.0), 0, error_);
            }

            /// @brief Freezes the first track and waits for its file, for four seconds at most.
            void freeze_first()
            {
                freezer_.freeze(0, error_);
                const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(4);
                while (freezer_.freeze_state(0) == FreezeState::Rendering &&
                       std::chrono::steady_clock::now() < deadline)
                {
                    poll();
                    std::this_thread::yield();
                }
            }

            /// @brief Runs a frame half a second after the last, so that rigs are compared.
            void poll()
            {
                now_ += 0.5;
                freezer_.poll(now_, error_);
            }

            Session session_;
            TrackFreezer freezer_;
            std::string error_;
            double now_ = 0.0;
    };
} // namespace

TEST_F(Medium_TrackFreezer, AFrozenTrackPlaysTheFileItsRigWasRenderedInto)
{
    freeze_first();

    ASSERT_EQ(freezer_.freeze_state(0), FreezeState::Frozen) << error_;
    const std::string path = session_.timeline().rendered_file(0);
    ASSERT_TRUE(files().exists(path));
    EXPECT_EQ(files().read(path).channel(0)[2400], 0.25f);
}

TEST_F(Medium_TrackFreezer, ThawingPlaysTheClipsAgainAndDeletesTheFile)
{
    freeze_first();
    const std::string path = session_.timeline().rendered_file(0);

    freezer_.thaw(0);

    EXPECT_EQ(freezer_.freeze_state(0), FreezeState::Live);
    EXPECT_EQ(session_.timeline().rendered_file(0), "");
    EXPECT_FALSE(files().exists(path));
}

TEST_F(Medium_TrackFreezer, AnEditedClipThawsItsTrack)
{
    freeze_first();
    Arrangement moved = session_.timeline().arrangement();
    moved.lanes[0].clips[0].start_frame = 9600;
    session_.timeline().commit(moved);

    poll();

    EXPECT_EQ(freezer_.freeze_state(0), FreezeState::Live);
}

TEST_F(Medium_TrackFreezer, ATurnedKnobThawsItsTrack)
{
    freeze_first();
    ASSERT_EQ(freezer_.freeze_state(0), FreezeState::Frozen) << error_;
    TestSupport::append_slot(session_.rig(0), "sushidsp.tubedreamer");

    poll();

    EXPECT_EQ(freezer_.freeze_state(0), FreezeState::Live);
}

TEST_F(Medium_TrackFreezer, AnEditOnAnotherTrackLeavesAFrozenTrackFrozen)
{
    freeze_first();
    TestSupport::append_slot(session_.rig(1), "sushidsp.tubedreamer");

    poll();

    EXPECT_EQ(freezer_.freeze_state(0), FreezeState::Frozen);
}

TEST_F(Medium_TrackFreezer, AFrozenTrackStaysFrozenWhenATrackBeforeItIsRemoved)
{
    session_.timeline().place_clip(1, "memory/riff.wav", 0, error_);
    ASSERT_TRUE(freezer_.freeze(1, error_)) << error_;
    session_.remove_track(0, false, error_);

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(4);
    while (freezer_.freeze_state(0) == FreezeState::Rendering &&
           std::chrono::steady_clock::now() < deadline)
    {
        poll();
        std::this_thread::yield();
    }

    EXPECT_EQ(freezer_.freeze_state(0), FreezeState::Frozen) << error_;
}

TEST_F(Medium_TrackFreezer, AnEmptyTrackIsRefused)
{
    EXPECT_FALSE(freezer_.freeze(1, error_));
    EXPECT_NE(error_, "");
}

TEST_F(Medium_TrackFreezer, ATrackThatPassesItsRigByIsRefused)
{
    TrackStrip strip = session_.strip(0);
    strip.rig_bypassed = true;
    session_.set_strip(0, strip);

    EXPECT_FALSE(freezer_.freeze(0, error_));
    EXPECT_NE(error_, "");
}
