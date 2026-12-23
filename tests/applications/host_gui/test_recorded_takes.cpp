/**************************************************************************/
/* test_recorded_takes.cpp                                                */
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
 * @file test_recorded_takes.cpp
 * @brief Tests how a recording is cut into clips.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "recorded_takes.hpp"

using SushiDSP::RolledRun;

namespace
{
    /// @brief Builds the cut of a file whose input arrives a hundred frames late.
    TakeCut cut_of(std::uint64_t file_frames)
    {
        TakeCut cut;
        cut.file_frames = file_frames;
        cut.latency_frames = 100;
        cut.shortest_pass = 50;
        return cut;
    }
} // namespace

TEST(Small_RecordedTakes, ATakeLiesWhereItWasPlayedNotWhereItArrived)
{
    const std::vector<ClipPlacement> takes = takes_of({{0, 5000, 1000}}, cut_of(1000), "t.wav");

    ASSERT_EQ(takes.size(), 1u);
    EXPECT_EQ(takes[0].path, "t.wav");
    EXPECT_EQ(takes[0].start_frame, 5000u);
    EXPECT_EQ(takes[0].take_offset, 100u);
    EXPECT_EQ(takes[0].length_frames, 900u);
}

TEST(Small_RecordedTakes, EachPassOfALoopIsAClipOfItsOwn)
{
    const std::vector<ClipPlacement> takes =
        takes_of({{0, 0, 400}, {400, 0, 400}, {800, 0, 400}}, cut_of(1200), "t.wav");

    ASSERT_EQ(takes.size(), 3u);
    EXPECT_EQ(takes[0].length_frames, 400u);
    EXPECT_EQ(takes[1].take_offset, 500u);
    EXPECT_EQ(takes[2].length_frames, 300u);
}

TEST(Small_RecordedTakes, AShortRestAfterTheLastTurnIsNoPass)
{
    EXPECT_EQ(takes_of({{0, 0, 400}, {400, 0, 40}}, cut_of(5000), "t.wav").size(), 1u);
}

TEST(Small_RecordedTakes, AShortFirstTakeIsKept)
{
    EXPECT_EQ(takes_of({{0, 0, 40}}, cut_of(5000), "t.wav").size(), 1u);
}

TEST(Small_RecordedTakes, APunchKeepsOnlyItsStretch)
{
    TakeCut cut = cut_of(5000);
    cut.punch = TimelineStretch{1200, 1500};

    const std::vector<ClipPlacement> takes = takes_of({{0, 1000, 1000}}, cut, "t.wav");

    ASSERT_EQ(takes.size(), 1u);
    EXPECT_EQ(takes[0].start_frame, 1200u);
    EXPECT_EQ(takes[0].take_offset, 300u);
    EXPECT_EQ(takes[0].length_frames, 300u);
}

TEST(Small_RecordedTakes, ATakeOutsideThePunchGivesNoClip)
{
    TakeCut cut = cut_of(5000);
    cut.punch = TimelineStretch{9000, 9500};

    EXPECT_TRUE(takes_of({{0, 1000, 1000}}, cut, "t.wav").empty());
}

TEST(Small_RecordedTakes, TheLastRollIsAllThePassesSinceTheTapeLastStarted)
{
    const std::vector<RolledRun> roll =
        last_roll({{0, 0, 400}, {900, 0, 400}, {1300, 0, 400}, {1700, 0, 100}});

    ASSERT_EQ(roll.size(), 3u);
    EXPECT_EQ(roll.front().stream_frame, 900u);
}

TEST(Small_RecordedTakes, TheFirstSoundIsFoundWithALeadBeforeIt)
{
    std::vector<float> samples(1000, 0.0005f);
    samples[600] = -0.1f;

    EXPECT_EQ(first_sound(samples, 100), 500u);
    EXPECT_EQ(first_sound(samples, 900), 0u);
}

TEST(Small_RecordedTakes, ASilentRecordingHasNoFirstSound)
{
    EXPECT_EQ(first_sound(std::vector<float>(1000, 0.0005f), 100), 1000u);
}
