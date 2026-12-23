/**************************************************************************/
/* test_input_capture.cpp                                                 */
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
 * @file test_input_capture.cpp
 * @brief Tests what InputCapture remembers of the input.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>

#include "input_capture.hpp"

namespace
{
    constexpr std::uint32_t K_BLOCK = 100;

    /// @brief Holds a memory of a second at a rate of a thousand.
    class Small_InputCapture : public ::testing::Test
    {
        protected:
            Small_InputCapture() : capture_(1000.0, 1.0)
            {
            }

            /// @brief Plays blocks of one level.
            void play(float level, int blocks, bool rolling)
            {
                const std::vector<float> samples(K_BLOCK, level);
                for (int block = 0; block < blocks; ++block)
                {
                    capture_.write(samples.data(), K_BLOCK, transport_, rolling);
                    if (rolling)
                    {
                        transport_.advance(K_BLOCK);
                    }
                }
            }

            SushiDSP::Transport transport_;
            InputCapture capture_;
    };
} // namespace

TEST_F(Small_InputCapture, WhatWasPlayedIsRemembered)
{
    play(0.25f, 2, false);
    play(0.5f, 1, false);

    const InputCapture::Captured captured = capture_.everything();

    ASSERT_EQ(captured.samples.size(), 300u);
    EXPECT_EQ(captured.samples[199], 0.25f);
    EXPECT_EQ(captured.samples[200], 0.5f);
    EXPECT_TRUE(captured.runs.empty());
}

TEST_F(Small_InputCapture, ARunIsCountedFromTheFirstSampleStillRemembered)
{
    transport_.play();
    play(0.25f, 5, false);
    play(0.5f, 8, true);

    const InputCapture::Captured captured = capture_.everything();

    // The memory holds no less than its second, so what is left of the run is whole.
    ASSERT_EQ(captured.runs.size(), 1u);
    const SushiDSP::RolledRun run = captured.runs[0];
    EXPECT_EQ(run.frames, 800u);
    EXPECT_EQ(run.stream_frame + run.frames, captured.samples.size());
    EXPECT_EQ(captured.samples[run.stream_frame], 0.5f);
    EXPECT_EQ(captured.samples[run.stream_frame - 1], 0.25f);
}

TEST_F(Small_InputCapture, ARunWhoseBeginningIsForgottenBeginsLaterOnTheTimeline)
{
    transport_.play();
    play(0.5f, 60, true);

    const InputCapture::Captured captured = capture_.everything();

    ASSERT_EQ(captured.runs.size(), 1u);
    EXPECT_EQ(captured.runs[0].stream_frame, 0u);
    EXPECT_EQ(captured.runs[0].timeline_frame, 6000u - captured.samples.size());
}

TEST_F(Small_InputCapture, SinceGivesOnlyWhatIsNew)
{
    play(0.25f, 1, false);
    const std::uint64_t seen = capture_.frames_heard();
    play(0.5f, 1, false);

    EXPECT_EQ(capture_.since(seen), std::vector<float>(K_BLOCK, 0.5f));
}

TEST_F(Small_InputCapture, WritePerformsNoHeapAllocation)
{
    transport_.play();
    const std::vector<float> samples(K_BLOCK, 0.5f);
    SushiDSP::test::AllocationTrap trap;

    trap.arm();
    capture_.write(samples.data(), K_BLOCK, transport_, true);
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
