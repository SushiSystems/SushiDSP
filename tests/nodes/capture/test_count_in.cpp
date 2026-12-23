/**************************************************************************/
/* test_count_in.cpp                                                      */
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
 * @file test_count_in.cpp
 * @brief Tests how long CountIn counts and what it clicks.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/nodes/capture/count_in.hpp>
#include <SushiDSP/nodes/capture/metronome.hpp>
#include <SushiDSP/nodes/capture/musical_clock.hpp>

namespace
{
    constexpr double K_RATE = 48000.0;

    /// @brief Holds the frames of a beat at 240 beats a minute and 48 kHz.
    constexpr std::uint32_t K_BEAT = 12000;

    /// @brief Holds the frames a click lasts at 48 kHz: 30 ms.
    constexpr std::uint32_t K_CLICK = 1440;

    /// @brief Holds a count-in and a clock at 240 beats a minute in four four.
    class Small_CountIn : public ::testing::Test
    {
        protected:
            Small_CountIn() : count_(K_RATE)
            {
                clock_.set_sample_rate(K_RATE);
                clock_.set_tempo(240.0);
                clock_.set_meter(4, 4);
            }

            /// @brief Runs one block of the count.
            /// @return How many of its frames belonged to the count.
            std::uint32_t run(std::uint32_t frames)
            {
                heard_.assign(frames, 0.0f);
                float* outputs[1] = {heard_.data()};
                return count_.process(outputs, 1, frames, clock_);
            }

            /// @brief Returns the loudest sample of a stretch of the last block.
            float loudest(std::uint32_t begin, std::uint32_t end) const
            {
                float peak = 0.0f;
                for (std::uint32_t frame = begin; frame < end; ++frame)
                {
                    peak = std::max(peak, std::fabs(heard_[frame]));
                }
                return peak;
            }

            SushiDSP::CountIn count_;
            SushiDSP::MusicalClock clock_;
            std::vector<float> heard_;
    };
} // namespace

TEST_F(Small_CountIn, CountInLastsTheBarsAskedForToTheSample)
{
    count_.start(2, clock_, 1.0, 1.0f);

    EXPECT_EQ(run(7 * K_BEAT), 7 * K_BEAT);
    EXPECT_EQ(run(7 * K_BEAT), K_BEAT);
    EXPECT_FALSE(count_.counting());
}

TEST_F(Small_CountIn, CountInOfNoBarsCountsNothing)
{
    count_.start(0, clock_, 1.0, 1.0f);

    EXPECT_FALSE(count_.counting());
    EXPECT_EQ(run(64), 0u);
}

TEST_F(Small_CountIn, CountInClicksOnABeatAndIsSilentAfterTheClick)
{
    count_.start(1, clock_, 1.0, 1.0f);

    run(3 * K_BEAT);

    EXPECT_GT(loudest(2 * K_BEAT, 2 * K_BEAT + K_CLICK), 0.1f);
    EXPECT_EQ(loudest(2 * K_BEAT + K_CLICK, 3 * K_BEAT), 0.0f);
}

TEST_F(Small_CountIn, CountInAtHalfSpeedLastsTwiceAsLong)
{
    count_.start(1, clock_, 0.5, 1.0f);

    EXPECT_EQ(run(9 * K_BEAT), 8 * K_BEAT);
}

TEST_F(Small_CountIn, BeatsLeftCountsTheBeatBeingHeard)
{
    count_.start(1, clock_, 1.0, 1.0f);
    const std::uint32_t at_first = count_.beats_left(clock_);

    run(K_BEAT);

    EXPECT_EQ(at_first, 4u);
    EXPECT_EQ(count_.beats_left(clock_), 3u);
}

TEST_F(Small_CountIn, CancelEndsTheCountAtOnce)
{
    count_.start(1, clock_, 1.0, 1.0f);

    count_.cancel();

    EXPECT_FALSE(count_.counting());
    EXPECT_EQ(count_.frames_due(64), 0u);
}

TEST_F(Small_CountIn, ProcessPerformsNoHeapAllocation)
{
    count_.start(1, clock_, 1.0, 1.0f);
    std::vector<float> block(256, 0.0f);
    float* outputs[1] = {block.data()};
    SushiDSP::test::AllocationTrap trap;

    trap.arm();
    count_.process(outputs, 1, 256, clock_);
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
