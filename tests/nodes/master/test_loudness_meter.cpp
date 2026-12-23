/**************************************************************************/
/* test_loudness_meter.cpp                                                */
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
 * @file test_loudness_meter.cpp
 * @brief Tests LoudnessMeter against the tones of EBU Tech 3341.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/nodes/master/loudness_meter.hpp>

namespace
{
    constexpr double K_RATE = 48000.0;
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Holds the frames of 100 ms.
    constexpr std::uint32_t K_PIECE = 4800;

    /// @brief Holds the tolerance EBU Tech 3341 allows a meter, in LU.
    constexpr float K_TOLERANCE = 0.1f;

    /// @brief Plays a stereo tone of 1 kHz into a meter, 100 ms a block.
    /// @param level_db The peak level of each channel, in dBFS.
    /// @param pieces How many times 100 ms.
    void play_tone(SushiDSP::LoudnessMeter& meter, double level_db, int pieces, bool counts = true)
    {
        const double amplitude = std::pow(10.0, level_db / 20.0);
        std::vector<float> samples(K_PIECE);
        for (std::uint32_t frame = 0; frame < K_PIECE; ++frame)
        {
            // 100 ms holds a hundred whole periods, so every block is the same.
            samples[frame] =
                static_cast<float>(amplitude * std::sin(2.0 * K_PI * 1000.0 * frame / K_RATE));
        }
        const float* channels[2] = {samples.data(), samples.data()};
        for (int piece = 0; piece < pieces; ++piece)
        {
            meter.process(channels, K_PIECE, counts);
        }
    }

    class Small_LoudnessMeter : public ::testing::Test
    {
        protected:
            Small_LoudnessMeter()
            {
                meter_.prepare(K_RATE);
            }

            SushiDSP::LoudnessMeter meter_;
    };

    /// @brief Holds the cases that hear several seconds.
    class Medium_LoudnessMeter : public Small_LoudnessMeter
    {
    };
} // namespace

TEST_F(Small_LoudnessMeter, SilenceReadsTheFloor)
{
    play_tone(meter_, -300.0, 4);

    EXPECT_EQ(meter_.read().momentary, SushiDSP::K_LOUDNESS_FLOOR);
    EXPECT_EQ(meter_.read().integrated, SushiDSP::K_LOUDNESS_FLOOR);
}

// Tech 3341, case 1: a stereo tone of 1 kHz at -23 dBFS a channel is -23 LUFS.
TEST_F(Small_LoudnessMeter, TheReferenceToneReadsMinusTwentyThreeMomentary)
{
    play_tone(meter_, -23.0, 5);

    EXPECT_NEAR(meter_.read().momentary, -23.0f, K_TOLERANCE);
}

TEST_F(Medium_LoudnessMeter, TheReferenceToneReadsMinusTwentyThreeShortTerm)
{
    play_tone(meter_, -23.0, 31);

    EXPECT_NEAR(meter_.read().short_term, -23.0f, K_TOLERANCE);
}

TEST_F(Medium_LoudnessMeter, AQuietBeginningAndEndDoNotPullTheSongDown)
{
    // Six blocks are loud in part; tests/nodes/master/README.md works out their mean.
    play_tone(meter_, -36.0, 10);
    play_tone(meter_, -23.0, 60);
    play_tone(meter_, -36.0, 10);

    EXPECT_NEAR(meter_.read().integrated, -23.20f, K_TOLERANCE);
}

TEST_F(Small_LoudnessMeter, WhatIsHeardWhileTheTapeStandsIsNoPartOfTheSong)
{
    play_tone(meter_, -23.0, 6, false);

    EXPECT_EQ(meter_.read().integrated, SushiDSP::K_LOUDNESS_FLOOR);
    EXPECT_EQ(meter_.read().true_peak, SushiDSP::K_LOUDNESS_FLOOR);
}

TEST_F(Small_LoudnessMeter, TheTruePeakIsTheHighestOfTheSong)
{
    play_tone(meter_, -6.0, 1);
    play_tone(meter_, -30.0, 1);

    EXPECT_NEAR(meter_.read().true_peak, -6.0f, 0.2f);
}

TEST_F(Small_LoudnessMeter, RestartForgetsTheSong)
{
    play_tone(meter_, -6.0, 5);

    meter_.restart();
    play_tone(meter_, -300.0, 1);

    EXPECT_EQ(meter_.read().integrated, SushiDSP::K_LOUDNESS_FLOOR);
    EXPECT_EQ(meter_.read().true_peak, SushiDSP::K_LOUDNESS_FLOOR);
}

TEST_F(Small_LoudnessMeter, ProcessPerformsNoHeapAllocation)
{
    const std::vector<float> samples(K_PIECE, 0.25f);
    const float* channels[2] = {samples.data(), samples.data()};
    SushiDSP::test::AllocationTrap trap;

    trap.arm();
    meter_.process(channels, K_PIECE, true);
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
