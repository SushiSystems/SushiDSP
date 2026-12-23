/**************************************************************************/
/* test_take_recorder.cpp                                                 */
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
 * @file test_take_recorder.cpp
 * @brief Tests the files a take is written into.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>

#include "audio_files.hpp"
#include "take_recorder.hpp"

namespace
{
    constexpr std::uint32_t K_BLOCK = 64;

    /// @brief Holds a recorder that writes into memory.
    class Medium_TakeRecorder : public ::testing::Test
    {
        protected:
            Medium_TakeRecorder() : recorder_({48000.0, K_BLOCK, 1}, files_)
            {
            }

            /// @brief Gives the recorder a block of one level, heard at half of it.
            void write(float level, bool rolling)
            {
                const std::vector<float> played(K_BLOCK, level);
                const std::vector<float> heard(K_BLOCK, level / 2.0f);
                const float* const channels[1] = {heard.data()};
                recorder_.write(channels, played.data(), K_BLOCK, transport_, rolling);
                if (rolling)
                {
                    transport_.advance(K_BLOCK);
                }
            }

            SushiDSP::host::InMemoryAudioFiles files_;
            SushiDSP::Transport transport_;
            TakeRecorder recorder_;
            std::string error_;
    };
} // namespace

TEST_F(Medium_TakeRecorder, WhatWasPlayedAndWhatWasHeardGoIntoTwoFiles)
{
    ASSERT_TRUE(recorder_.arm("takes", "solo", error_)) << error_;
    write(0.5f, false);

    const TakeRecorder::Recording recording = recorder_.stop();

    EXPECT_EQ(recording.dry_path, "takes/solo-dry.wav");
    EXPECT_EQ(recording.frames, K_BLOCK);
    EXPECT_EQ(files_.read("takes/solo-dry.wav").channel(0)[10], 0.5f);
    EXPECT_EQ(files_.read("takes/solo-processed.wav").channel(0)[10], 0.25f);
}

TEST_F(Medium_TakeRecorder, ATakeNamesTheFramesTheTapeRolledOver)
{
    transport_.seek(1000);
    transport_.record();
    ASSERT_TRUE(recorder_.arm("takes", "solo", error_)) << error_;
    write(0.5f, false);
    write(0.5f, true);
    write(0.5f, true);

    const TakeRecorder::Recording recording = recorder_.stop();

    ASSERT_EQ(recording.runs.size(), 1u);
    EXPECT_EQ(recording.runs[0].stream_frame, K_BLOCK);
    EXPECT_EQ(recording.runs[0].timeline_frame, 1000u);
    EXPECT_EQ(recording.runs[0].frames, 2u * K_BLOCK);
}

TEST_F(Medium_TakeRecorder, ATakeNeverReplacesAnother)
{
    files_.add("takes/solo-dry.wav", 48000.0, {{0.1f}});
    files_.add("takes/solo-2-processed.wav", 48000.0, {{0.1f}});

    ASSERT_TRUE(recorder_.arm("takes", "solo", error_)) << error_;

    EXPECT_EQ(recorder_.stop().dry_path, "takes/solo-3-dry.wav");
}

TEST_F(Medium_TakeRecorder, AFileThatCannotBeOpenedIsRefusedWithAReason)
{
    files_.refuse_writing("takes/solo-dry.wav");

    EXPECT_FALSE(recorder_.arm("takes", "solo", error_));

    EXPECT_NE(error_, "");
    EXPECT_FALSE(recorder_.recording());
}

TEST_F(Medium_TakeRecorder, WriteWhileNothingIsArmedPerformsNoHeapAllocation)
{
    const std::vector<float> samples(K_BLOCK, 0.5f);
    const float* const channels[1] = {samples.data()};
    SushiDSP::test::AllocationTrap trap;

    trap.arm();
    recorder_.write(channels, samples.data(), K_BLOCK, transport_, true);
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
