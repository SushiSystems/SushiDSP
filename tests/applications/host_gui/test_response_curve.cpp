/**************************************************************************/
/* test_response_curve.cpp                                                */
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
 * @file test_response_curve.cpp
 * @brief Checks the level an impulse response's curve reads at each frequency.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "response_curve.hpp"

namespace
{
    constexpr std::size_t K_POINTS = 100;

    /// @brief Returns the place of a frequency along a curve.
    std::size_t point_of(double hz)
    {
        const double share =
            std::log2(hz / K_CURVE_LOW_HZ) / std::log2(K_CURVE_HIGH_HZ / K_CURVE_LOW_HZ);
        return static_cast<std::size_t>(std::lround(share * (K_POINTS - 1.0)));
    }
} // namespace

TEST(Small_ResponseCurve, AHalvedImpulseIsFlatSixDecibelsDown)
{
    const std::vector<float> curve = response_curve({{0.5f}, 48000.0}, K_POINTS);

    ASSERT_EQ(curve.size(), K_POINTS);
    const auto [low, high] = std::minmax_element(curve.begin(), curve.end());
    EXPECT_NEAR(*low, -6.02f, 0.01f);
    EXPECT_NEAR(*high, -6.02f, 0.01f);
}

TEST(Small_ResponseCurve, TwoImpulsesLeaveANotchWhereTheyCancel)
{
    // Twelve samples at 48 kHz are a quarter of a millisecond, half a period of 2 kHz.
    std::vector<float> samples(13, 0.0f);
    samples.front() = 0.5f;
    samples.back() = 0.5f;

    const std::vector<float> curve = response_curve({samples, 48000.0}, K_POINTS);

    EXPECT_NEAR(curve[point_of(50.0)], 0.0f, 0.05f);
    EXPECT_LT(curve[point_of(2000.0)], -20.0f);
}

TEST(Small_ResponseCurve, SilenceLiesAtTheBottom)
{
    const std::vector<float> curve = response_curve({{0.0f}, 48000.0}, K_POINTS);

    EXPECT_EQ(curve[K_POINTS / 2], -120.0f);
}
