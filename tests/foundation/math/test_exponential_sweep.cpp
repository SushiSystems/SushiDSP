/**************************************************************************/
/* test_exponential_sweep.cpp                                             */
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
 * @file test_exponential_sweep.cpp
 * @brief Tests the exponential sine sweep.
 * @author Mustafa Garip
 */

#include <cmath>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/math/exponential_sweep.hpp>

namespace
{
    /// @brief Counts the sign changes of a stretch.
    std::size_t crossings(const std::vector<float>& samples, std::size_t begin, std::size_t end)
    {
        std::size_t count = 0;
        for (std::size_t n = begin + 1; n < end; ++n)
        {
            count += std::signbit(samples[n]) != std::signbit(samples[n - 1]) ? 1u : 0u;
        }
        return count;
    }
} // namespace

TEST(Small_ExponentialSweep, SweepPassesTheGeometricMeanHalfway)
{
    const std::vector<float> sweep =
        SushiDSP::exponential_sweep(48000.0, 100.0, 10000.0, 1.0, 1.0f);

    // Around the middle, 0.02 s of 1 kHz cross zero 40 times.
    EXPECT_NEAR(static_cast<double>(crossings(sweep, 23520, 24480)), 40.0, 1.0);
}

TEST(Small_ExponentialSweep, SweepStartsAtZeroAndLastsAsLongAsAsked)
{
    const std::vector<float> sweep = SushiDSP::exponential_sweep(44100.0, 20.0, 22050.0, 0.5, 0.5f);

    EXPECT_EQ(sweep.size(), 22050u);
    EXPECT_EQ(sweep.front(), 0.0f);
}
