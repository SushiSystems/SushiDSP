/**************************************************************************/
/* test_session_recorder.cpp                                              */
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
 * @file test_session_recorder.cpp
 * @brief Tests how a take reaches its lane.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "audio_files.hpp"
#include "session_timeline.hpp"

namespace
{
    constexpr std::uint32_t K_BLOCK = 100;
    constexpr double K_RATE = 1000.0;

    /// @brief Holds a timeline whose recorder the test plays into, at a rate of a thousand.
    class Medium_SessionRecorder : public ::testing::Test
    {
        protected:
            Medium_SessionRecorder() : timeline_({K_RATE, K_BLOCK, 1}, files_)
            {
                timeline_.set_selected_track(0);
                timeline_.recorder().set_default_take_folder("takes");
                timeline_.recorder().remember_input(10.0);
            }

            /// @brief Plays blocks of one level while the tape does what it does.
            void play(float level, int blocks)
            {
                const std::vector<float> samples(K_BLOCK, level);
                const float* const heard[1] = {samples.data()};
                SushiDSP::Transport& tape = timeline_.transport();
                for (int block = 0; block < blocks; ++block)
                {
                    const bool rolling = tape.state() != SushiDSP::TransportState::Stopped;
                    recorder().write(heard, samples.data(), K_BLOCK, rolling);
                    if (rolling)
                    {
                        tape.advance(K_BLOCK);
                    }
                }
            }

            /// @brief Arms a take, plays it and ends it.
            void record(const std::string& name, int blocks)
            {
                recorder().arm_recording(name, error_);
                play(0.5f, blocks);
                recorder().stop_recording(&error_);
                timeline_.transport().stop();
            }

            /// @brief Returns what records.
            SessionRecorder& recorder()
            {
                return timeline_.recorder();
            }

            /// @brief Reads the clips of a lane.
            const std::vector<ClipPlacement>& clips_on(std::size_t lane) const
            {
                return timeline_.arrangement().lanes[lane].clips;
            }

            SushiDSP::host::InMemoryAudioFiles files_;
            SessionTimeline timeline_;
            std::string error_;
    };
} // namespace

TEST_F(Medium_SessionRecorder, ATakeLandsOnTheSelectedLaneWhereTheTapeStood)
{
    timeline_.set_selected_track(1);
    timeline_.transport().seek(700);

    record("solo", 10);

    EXPECT_EQ(error_, "");
    ASSERT_EQ(clips_on(1).size(), 1u);
    EXPECT_EQ(clips_on(1)[0].start_frame, 700u);
    EXPECT_EQ(clips_on(1)[0].length_frames, 1000u);
    EXPECT_EQ(clips_on(1)[0].path, "takes/solo-dry.wav");
}

TEST_F(Medium_SessionRecorder, AnArmedLaneTakesTheTakeBeforeTheSelectedOne)
{
    timeline_.set_record_track(2);

    record("solo", 10);

    EXPECT_TRUE(clips_on(0).empty());
    EXPECT_EQ(clips_on(2).size(), 1u);
}

TEST_F(Medium_SessionRecorder, ATakeIsMovedBackByTheDelayOfTheInput)
{
    recorder().set_input_latency(150);

    record("solo", 10);

    ASSERT_EQ(clips_on(0).size(), 1u);
    EXPECT_EQ(clips_on(0)[0].start_frame, 0u);
    EXPECT_EQ(clips_on(0)[0].take_offset, 150u);
}

TEST_F(Medium_SessionRecorder, ASecondTakeLiesOverTheFirstWhichStays)
{
    record("solo", 10);
    timeline_.transport().seek(0);

    record("solo", 10);

    ASSERT_EQ(clips_on(0).size(), 2u);
    EXPECT_EQ(clips_on(0)[0].layer + clips_on(0)[1].layer, 1u);
    EXPECT_NE(clips_on(0)[0].path, clips_on(0)[1].path);
}

TEST_F(Medium_SessionRecorder, EachPassOfTheLoopIsATakeOfItsOwn)
{
    timeline_.set_span({0, 1000, true, false});

    record("solo", 25);

    // The rest of 500 frames lasts as long as the shortest pass, so it counts.
    EXPECT_EQ(clips_on(0).size(), 3u);
}

TEST_F(Medium_SessionRecorder, APunchedTakeKeepsOnlyTheSpan)
{
    timeline_.set_span({300, 700, false, true});

    record("solo", 10);

    ASSERT_EQ(clips_on(0).size(), 1u);
    EXPECT_EQ(clips_on(0)[0].start_frame, 300u);
    EXPECT_EQ(clips_on(0)[0].length_frames, 400u);
}

TEST_F(Medium_SessionRecorder, ATakeOutsideThePunchIsRefusedAloud)
{
    timeline_.set_span({5000, 6000, false, true});

    record("solo", 10);

    EXPECT_TRUE(clips_on(0).empty());
    EXPECT_NE(error_, "");
}

TEST_F(Medium_SessionRecorder, ATakeOnRecordShowsWhereItGrows)
{
    recorder().arm_recording("solo", error_);
    play(0.5f, 4);
    recorder().poll_recording(error_);

    const std::optional<LiveTake> live = recorder().live_take();

    ASSERT_TRUE(live.has_value());
    ASSERT_EQ(live->passes.size(), 1u);
    EXPECT_EQ(live->passes[0].length_frames, 400u);
    ASSERT_NE(live->peaks, nullptr);
    EXPECT_EQ(live->peaks->frames(), 400u);
}

TEST_F(Medium_SessionRecorder, StoppingWithinTheCountInLeavesTheTapeWhereItStood)
{
    recorder().set_count_in_bars(1);
    timeline_.transport().seek(700);
    recorder().arm_recording("solo", error_);
    EXPECT_EQ(recorder().count_in_beats_left(), 4u);

    recorder().stop_recording(&error_);

    EXPECT_EQ(recorder().count_in_beats_left(), 0u);
    EXPECT_EQ(timeline_.transport().position_frames(), 700u);
    EXPECT_TRUE(clips_on(0).empty());
}

TEST_F(Medium_SessionRecorder, WhatWasPlayedBesideTheRollingTapeIsCaughtWhereItWasPlayed)
{
    timeline_.transport().play();
    play(0.0f, 10);
    play(0.5f, 10);

    ASSERT_TRUE(recorder().capture_input("idea", error_)) << error_;

    // The clip begins with the run, so that it keeps its place in the song.
    ASSERT_EQ(clips_on(0).size(), 1u);
    EXPECT_EQ(clips_on(0)[0].start_frame, 0u);
    EXPECT_EQ(clips_on(0)[0].length_frames, 2000u);
}

TEST_F(Medium_SessionRecorder, WhatWasPlayedWhileTheTapeStoodIsPutWhereItStands)
{
    timeline_.transport().seek(3000);
    play(0.0f, 20);
    play(0.5f, 10);

    ASSERT_TRUE(recorder().capture_input("idea", error_)) << error_;

    // A quarter of a second is kept before the first sound.
    ASSERT_EQ(clips_on(0).size(), 1u);
    EXPECT_EQ(clips_on(0)[0].start_frame, 3000u);
    EXPECT_EQ(clips_on(0)[0].length_frames, 1250u);
}

TEST_F(Medium_SessionRecorder, SilenceIsNotCaught)
{
    play(0.0f, 20);

    EXPECT_FALSE(recorder().capture_input("idea", error_));

    EXPECT_NE(error_, "");
    EXPECT_TRUE(clips_on(0).empty());
}
