/**************************************************************************/
/* test_test_tone.cpp                                                     */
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
 * @file test_test_tone.cpp
 * @brief Tests the making and the reading back of a test tone.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/deconvolution/test_tone.hpp>
#include <SushiDSP/foundation/math/exponential_sweep.hpp>

namespace
{
    /// @brief Returns the design of a tone short enough for a small test.
    SushiDSP::SweepDesign short_design()
    {
        SushiDSP::SweepDesign design;
        design.seconds = 1.0;
        design.tail_seconds = 0.25;
        return design;
    }
} // namespace

TEST(Small_TestTone, TonePeaksAtTheLevelAskedFor)
{
    const SushiDSP::TestTone tone = SushiDSP::make_test_tone(short_design());

    const auto [low, high] = std::minmax_element(tone.samples.begin(), tone.samples.end());

    EXPECT_NEAR(std::max(-*low, *high), std::pow(10.0, -6.0 / 20.0), 1e-3);
}

TEST(Small_TestTone, ToneIsSilentBetweenTheSweepAndTheLastMarker)
{
    const SushiDSP::TestTone tone = SushiDSP::make_test_tone(short_design());
    const auto tail =
        tone.samples.begin() + static_cast<std::ptrdiff_t>(tone.sweep_begin + tone.sweep_length);

    EXPECT_EQ(tone.tail_length, 12000u);
    EXPECT_EQ(std::count(tail, tail + 12000, 0.0f), 12000);
}

TEST(Small_TestTone, AToneReadFrom24BitsStandsWhereItWasMade)
{
    const SushiDSP::TestTone made = SushiDSP::make_test_tone(short_design());
    std::vector<float> rounded = made.samples;
    for (float& sample : rounded)
    {
        sample = std::round(sample * 8388607.0f) / 8388608.0f;
    }

    const SushiDSP::TestTone read = SushiDSP::read_test_tone(rounded, made.sample_rate);

    EXPECT_TRUE(read.has_markers);
    EXPECT_EQ(read.first_marker, made.first_marker);
    EXPECT_EQ(read.last_marker, made.last_marker);
    EXPECT_EQ(read.sweep_begin, made.sweep_begin);
    EXPECT_NEAR(static_cast<double>(read.sweep_length), static_cast<double>(made.sweep_length),
                4.0);
}

TEST(Small_TestTone, AnotherProgramsToneIsTheSoundBetweenItsSilences)
{
    std::vector<float> samples(300, 0.0f);
    const std::vector<float> sweep = SushiDSP::exponential_sweep(48000.0, 20.0, 20000.0, 0.5, 0.5f);
    samples.insert(samples.end(), sweep.begin(), sweep.end());
    samples.resize(samples.size() + 700, 0.0f);

    const SushiDSP::TestTone tone = SushiDSP::read_test_tone(samples, 48000.0);

    EXPECT_FALSE(tone.has_markers);
    EXPECT_NEAR(static_cast<double>(tone.sweep_begin), 300.0, 4.0);
    EXPECT_NEAR(static_cast<double>(tone.sweep_begin + tone.sweep_length), 24300.0, 4.0);
}

TEST(Small_TestTone, ASilentFileHoldsNoSweep)
{
    const SushiDSP::TestTone tone =
        SushiDSP::read_test_tone(std::vector<float>(200000, 0.0f), 48000.0);

    EXPECT_FALSE(tone.has_markers);
    EXPECT_EQ(tone.sweep_length, 0u);
}
