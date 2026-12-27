/**************************************************************************/
/* test_rack_preamp.cpp                                                   */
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
 * @file test_rack_preamp.cpp
 * @brief Tests the example program as a person's own test would, without WebAssembly.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/signal_measure/render.hpp>

#include "rack_preamp.cpp"

namespace
{
    constexpr double K_RATE = 192000.0;
    constexpr int K_GAIN = 0;
    constexpr int K_MASTER = 5;

    /// @brief Returns the preamp's answer to a sine with two of its knobs set.
    std::vector<float> played(float gain, float master, float level = 0.1f)
    {
        SushiDSP::Programs::Runner<RackPreamp> runner;
        float* const block = runner.prepare(K_RATE);
        runner.set_knob(K_GAIN, gain);
        runner.set_knob(K_MASTER, master);
        const std::vector<float> sine =
            SushiDSP::measure::sine_stimulus(220.0, K_RATE, 4096, level);
        std::copy(sine.begin(), sine.end(), block);
        runner.process(4096);
        return {block, block + 4096};
    }

    /// @brief Returns the largest sample.
    float peak_of(const std::vector<float>& samples)
    {
        float peak = 0.0f;
        for (const float sample : samples)
        {
            peak = std::max(peak, std::abs(sample));
        }
        return peak;
    }
} // namespace

TEST(Small_RackPreamp, SilenceStaysSilent)
{
    EXPECT_LT(peak_of(played(10.0f, 10.0f, 0.0f)), 1.0e-6f);
}

TEST(Small_RackPreamp, AClosedMasterIsSilent)
{
    EXPECT_EQ(peak_of(played(6.0f, 0.0f)), 0.0f);
}

TEST(Small_RackPreamp, OneStepOfTheMasterIsFiveDecibels)
{
    const float ratio = peak_of(played(6.0f, 6.0f)) / peak_of(played(6.0f, 5.0f));

    EXPECT_NEAR(20.0f * std::log10(ratio), 5.0f, 0.01f);
}

TEST(Small_RackPreamp, MoreGainPressesTwoLevelsTogether)
{
    const float clean = peak_of(played(0.0f, 5.0f, 0.02f)) / peak_of(played(0.0f, 5.0f, 0.01f));
    const float driven = peak_of(played(10.0f, 5.0f, 0.02f)) / peak_of(played(10.0f, 5.0f, 0.01f));

    EXPECT_GT(clean, 1.5f);
    EXPECT_LT(driven, 1.2f);
}
