/**************************************************************************/
/* test_ceiling_limiter.cpp                                               */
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
 * @file test_ceiling_limiter.cpp
 * @brief Tests that CeilingLimiter holds a mix under its ceiling.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/nodes/master/ceiling_limiter.hpp>
#include <SushiDSP/nodes/master/true_peak.hpp>

namespace
{
    constexpr double K_RATE = 48000.0;
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Returns a tone.
    std::vector<float> tone(double frequency_hz, float amplitude, std::size_t frames)
    {
        std::vector<float> samples(frames);
        for (std::size_t frame = 0; frame < frames; ++frame)
        {
            samples[frame] = amplitude * static_cast<float>(std::sin(
                                             2.0 * K_PI * frequency_hz *
                                             static_cast<double>(frame) / K_RATE));
        }
        return samples;
    }

    /// @brief Returns the highest true peak of a signal.
    float true_peak_of(const std::vector<float>& samples)
    {
        SushiDSP::TruePeak meter;
        float highest = 0.0f;
        for (const float sample : samples)
        {
            highest = std::max(highest, meter.push(sample));
        }
        return highest;
    }

    /// @brief Holds a limiter with its ceiling at half of full scale.
    class Small_CeilingLimiter : public ::testing::Test
    {
        protected:
            Small_CeilingLimiter()
            {
                limiter_.prepare(K_RATE);
                limiter_.set_ceiling_db(20.0f * std::log10(0.5f));
            }

            /// @brief Limits two channels in place.
            void limit(std::vector<float>& left, std::vector<float>& right)
            {
                float* channels[2] = {left.data(), right.data()};
                limiter_.process(channels, static_cast<std::uint32_t>(left.size()));
            }

            SushiDSP::CeilingLimiter limiter_;
    };
} // namespace

TEST_F(Small_CeilingLimiter, AMixUnderTheCeilingComesOutUnchangedAndLateByTheLatency)
{
    const std::vector<float> played = tone(440.0, 0.4f, 1024);
    std::vector<float> left = played;
    std::vector<float> right = played;

    limit(left, right);

    const std::size_t late = limiter_.latency_frames();
    ASSERT_LT(late, played.size());
    EXPECT_TRUE(std::equal(left.begin() + static_cast<std::ptrdiff_t>(late), left.end(),
                           played.begin()));
}

TEST_F(Small_CeilingLimiter, ALoudMixStaysUnderTheCeilingBetweenItsSamplesToo)
{
    // A tone near a quarter of the rate goes up to 3 dB higher than its samples.
    std::vector<float> left = tone(11000.0, 2.0f, 4096);
    std::vector<float> right = tone(700.0, 1.5f, 4096);

    limit(left, right);

    // The gain moves between the samples, which the 0.1 dB allows for.
    const float allowed = 0.5f * std::pow(10.0f, 0.1f / 20.0f);
    EXPECT_LT(true_peak_of(left), allowed);
    EXPECT_LT(true_peak_of(right), allowed);
}

TEST_F(Small_CeilingLimiter, TheGainComesDownBeforeThePeakArrives)
{
    std::vector<float> left(256, 0.25f);
    std::vector<float> right(256, 0.25f);
    left[128] = 2.0f;

    limit(left, right);

    const std::size_t peak = 128u + limiter_.latency_frames();
    EXPECT_LT(right[peak - 8], 0.25f);
    EXPECT_GT(right[peak - 8], 0.0f);
}

TEST_F(Small_CeilingLimiter, APeakOnOneChannelTurnsBothDown)
{
    std::vector<float> left = tone(700.0, 2.0f, 1024);
    std::vector<float> right(1024, 0.25f);

    limit(left, right);

    EXPECT_LT(right.back(), 0.125f);
}

TEST_F(Small_CeilingLimiter, TheGainComesBackAfterThePeak)
{
    std::vector<float> left(48000, 0.25f);
    std::vector<float> right(48000, 0.25f);
    left[128] = 2.0f;

    limit(left, right);

    // Twelve time constants after the peak, what is left of the reduction is under 1e-5.
    EXPECT_NEAR(right.back(), 0.25f, 0.25f * 1.0e-5f);
}

TEST_F(Small_CeilingLimiter, TakeReductionTellsTheLowestGainOnce)
{
    std::vector<float> left = tone(700.0, 1.0f, 1024);
    std::vector<float> right = left;
    limit(left, right);

    const float lowest = limiter_.take_reduction();

    // A tone of amplitude one under a ceiling of a half takes a gain of a half.
    EXPECT_NEAR(lowest, 0.5f, 0.01f);
    EXPECT_EQ(limiter_.take_reduction(), 1.0f);
}

TEST_F(Small_CeilingLimiter, ResetSilencesTheDelay)
{
    std::vector<float> left(256, 0.25f);
    std::vector<float> right(256, 0.25f);
    limit(left, right);

    limiter_.reset();
    std::vector<float> silence(256, 0.0f);
    std::vector<float> other(256, 0.0f);
    limit(silence, other);

    EXPECT_EQ(silence, std::vector<float>(256, 0.0f));
}

TEST_F(Small_CeilingLimiter, ProcessPerformsNoHeapAllocation)
{
    std::vector<float> left = tone(700.0, 2.0f, 512);
    std::vector<float> right = left;
    SushiDSP::test::AllocationTrap trap;

    trap.arm();
    limit(left, right);
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
