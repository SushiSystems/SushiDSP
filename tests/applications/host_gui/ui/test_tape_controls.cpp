/**************************************************************************/
/* test_tape_controls.cpp                                                 */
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
 * @file test_tape_controls.cpp
 * @brief Tests what the transport's buttons and keys do.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "audio_files.hpp"
#include "session_timeline.hpp"
#include "ui/tape_controls.hpp"

namespace
{
    using SushiDSP::TransportState;

    /// @brief Holds a tape at rest over an empty timeline whose files live in memory.
    class Medium_TapeControls : public ::testing::Test
    {
        protected:
            Medium_TapeControls() : timeline_({48000.0, 64, 1}, files_)
            {
                timeline_.recorder().remember_input(1.0);
            }

            /// @brief Reads what the tape does.
            TransportState state() const
            {
                return timeline_.transport().state();
            }

            SushiDSP::host::InMemoryAudioFiles files_;
            SessionTimeline timeline_;
            ui::TapeControls controls_;
    };
} // namespace

TEST_F(Medium_TapeControls, PlayStartsAndStopsTheTape)
{
    controls_.toggle_play(timeline_, timeline_.recorder());
    const TransportState after_one = state();

    controls_.toggle_play(timeline_, timeline_.recorder());

    EXPECT_EQ(after_one, TransportState::Playing);
    EXPECT_EQ(state(), TransportState::Stopped);
}

TEST_F(Medium_TapeControls, RecordStartsATakeAndEndsItWithTheTape)
{
    EXPECT_EQ(controls_.toggle_record(timeline_, timeline_.recorder()), "");
    const bool after_one = timeline_.recorder().recording();

    controls_.toggle_record(timeline_, timeline_.recorder());

    EXPECT_TRUE(after_one);
    EXPECT_FALSE(timeline_.recorder().recording());
    EXPECT_EQ(state(), TransportState::Stopped);
}

TEST_F(Medium_TapeControls, PlayEndsATakeOnRecord)
{
    controls_.toggle_record(timeline_, timeline_.recorder());

    controls_.toggle_play(timeline_, timeline_.recorder());

    EXPECT_FALSE(timeline_.recorder().recording());
    EXPECT_EQ(state(), TransportState::Stopped);
}

TEST_F(Medium_TapeControls, ATakeWithoutANameIsRefused)
{
    controls_.take_name()[0] = '\0';

    EXPECT_NE(controls_.toggle_record(timeline_, timeline_.recorder()), "");
    EXPECT_FALSE(timeline_.recorder().recording());
}

TEST_F(Medium_TapeControls, CapturingSilenceSaysThatNothingWasPlayed)
{
    EXPECT_NE(controls_.capture(timeline_.recorder()), "");
}

TEST_F(Medium_TapeControls, RewindGoesBackToTheBeginning)
{
    timeline_.transport().seek(4800);

    ui::TapeControls::rewind(timeline_);

    EXPECT_EQ(timeline_.transport().position_frames(), 0u);
}

TEST_F(Medium_TapeControls, TheFirstLoopIsTheFirstFourBars)
{
    ui::TapeControls::toggle_loop(timeline_, std::nullopt);

    EXPECT_TRUE(timeline_.span().looped);
    EXPECT_EQ(timeline_.span().end_frame, 4u * 4u * 24000u);
    EXPECT_TRUE(timeline_.transport().has_loop());
}

TEST_F(Medium_TapeControls, LoopingWhatIsSelectedMarksIt)
{
    timeline_.set_span({0, 9000, true, false});

    ui::TapeControls::toggle_loop(timeline_, HeardStretch{1000, 5000, 0});
    const RulerSpan first = timeline_.span();
    ui::TapeControls::toggle_loop(timeline_, HeardStretch{1000, 5000, 0});

    EXPECT_EQ(first.begin_frame, 1000u);
    EXPECT_TRUE(first.looped);
    EXPECT_FALSE(timeline_.span().looped);
    EXPECT_FALSE(timeline_.transport().has_loop());
}
