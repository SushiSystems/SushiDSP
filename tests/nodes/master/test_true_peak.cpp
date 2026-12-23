/**************************************************************************/
/* test_true_peak.cpp                                                     */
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
 * @file test_true_peak.cpp
 * @brief Tests how high TruePeak reads a wave whose samples miss its top.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/master/true_peak.hpp>

namespace
{
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Returns the highest reading over a tone of amplitude one, once the filter is full.
    /// @param cycles_per_sample The tone's frequency over the sample rate.
    /// @param phase The phase of the first sample, in radians.
    float reading_of(double cycles_per_sample, double phase)
    {
        SushiDSP::TruePeak meter;
        float highest = 0.0f;
        for (int frame = 0; frame < 512; ++frame)
        {
            const double angle = 2.0 * K_PI * cycles_per_sample * frame + phase;
            const float peak = meter.push(static_cast<float>(std::sin(angle)));
            highest = frame < 64 ? 0.0f : std::max(highest, peak);
        }
        return 20.0f * std::log10(highest);
    }
} // namespace

// EBU Tech 3341 allows a true-peak meter +0.2 dB and -0.4 dB on this tone.
TEST(Small_TruePeak, TruePeakFindsTheTopBetweenTheSamplesOfAQuarterRateTone)
{
    // Every sample of this tone is at 0.707 of its top, so a sample peak reads 3 dB low.
    const float reading = reading_of(0.25, K_PI / 4.0);

    EXPECT_LT(reading, 0.2f);
    EXPECT_GT(reading, -0.4f);
}

TEST(Small_TruePeak, TruePeakReadsASlowToneAtItsAmplitude)
{
    const float reading = reading_of(1000.0 / 48000.0, 0.0);

    EXPECT_LT(reading, 0.2f);
    EXPECT_GT(reading, -0.4f);
}

TEST(Small_TruePeak, ResetForgetsWhatWasHeard)
{
    SushiDSP::TruePeak meter;
    meter.push(1.0f);

    meter.reset();

    EXPECT_EQ(meter.push(0.0f), 0.0f);
}
