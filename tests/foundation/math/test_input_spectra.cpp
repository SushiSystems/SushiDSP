/**************************************************************************/
/* test_input_spectra.cpp                                                 */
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
 * @file test_input_spectra.cpp
 * @brief Tests that a stream's past gives any response its sound.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/math/input_spectra.hpp>

namespace
{
    using SushiDSP::InputSpectra;
    using SushiDSP::ResponseSpectra;

    constexpr std::uint32_t K_PARTITION = 64;

    /// @brief Returns a response that is one sample some way in.
    ResponseSpectra delayed(std::uint32_t delay, float level)
    {
        std::vector<float> samples(delay + 1, 0.0f);
        samples[delay] = level;
        return ResponseSpectra(K_PARTITION, samples.data(), delay + 1);
    }

    /// @brief Returns a block of a ramp that starts at a value.
    std::vector<float> ramp_from(float start)
    {
        std::vector<float> block(K_PARTITION);
        for (std::uint32_t sample = 0; sample < K_PARTITION; ++sample)
        {
            block[sample] = start + 0.01f * static_cast<float>(sample);
        }
        return block;
    }

    /// @brief Returns how far a response's newest block is from a block times a level.
    float distance(InputSpectra& past, const ResponseSpectra& response,
                   const std::vector<float>& block, float level)
    {
        std::vector<float> output(K_PARTITION);
        past.convolve(response, output.data());
        float worst = 0.0f;
        for (std::uint32_t sample = 0; sample < K_PARTITION; ++sample)
        {
            worst = std::max(worst, std::fabs(output[sample] - level * block[sample]));
        }
        return worst;
    }
} // namespace

TEST(Small_InputSpectra, AResponseReachesIntoThePast)
{
    InputSpectra past(K_PARTITION, 2);
    past.push(ramp_from(0.1f).data());
    past.push(ramp_from(0.5f).data());

    EXPECT_LT(distance(past, delayed(K_PARTITION, 0.5f), ramp_from(0.1f), 0.5f), 1.0e-6f);
}

TEST(Small_InputSpectra, AResponseLeavesNothingBehindForTheNextOne)
{
    InputSpectra past(K_PARTITION, 2);
    past.push(ramp_from(0.1f).data());
    past.push(ramp_from(0.5f).data());
    std::vector<float> ignored(K_PARTITION);
    past.convolve(delayed(K_PARTITION, 1.0f), ignored.data());

    EXPECT_LT(distance(past, delayed(0, 0.25f), ramp_from(0.5f), 0.25f), 1.0e-6f);
}

TEST(Small_InputSpectra, AResetForgetsThePast)
{
    InputSpectra past(K_PARTITION, 2);
    past.push(ramp_from(0.5f).data());

    past.reset();
    past.push(std::vector<float>(K_PARTITION, 0.0f).data());

    EXPECT_EQ(distance(past, delayed(K_PARTITION, 1.0f), ramp_from(0.0f), 0.0f), 0.0f);
}
