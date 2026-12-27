/**************************************************************************/
/* test_fractional_delay.cpp                                              */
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
 * @file test_fractional_delay.cpp
 * @brief Tests the delay of a signal by whole samples and by a fraction of one.
 * @author Mustafa Garip
 */

#include <cmath>
#include <complex>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/math/fractional_delay.hpp>

namespace
{
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Computes a signal's transform at one angular frequency.
    std::complex<double> transform_at(const std::vector<float>& signal, double radians)
    {
        std::complex<double> sum = 0.0;
        for (std::size_t i = 0; i < signal.size(); ++i)
        {
            sum +=
                static_cast<double>(signal[i]) * std::polar(1.0, -radians * static_cast<double>(i));
        }
        return sum;
    }

    /// The delays that take the all-pass through each of its orders.
    class FractionalDelay : public ::testing::TestWithParam<double>
    {
    };

    using Small_FractionalDelay = FractionalDelay;
} // namespace

TEST(Small_FractionalDelayOfWholeSamples, ShiftsTheSignal)
{
    const std::vector<float> expected{0.0f, 0.0f, 1.0f, 2.0f, 3.0f};

    EXPECT_EQ(SushiDSP::delayed({1.0f, 2.0f, 3.0f, 4.0f}, 2.0, 5), expected);
}

TEST_P(Small_FractionalDelay, KeepsTheMagnitudeUpToNyquist)
{
    const std::vector<float> impulse = SushiDSP::delayed({1.0f}, GetParam(), 512);

    EXPECT_NEAR(std::abs(transform_at(impulse, 0.1)), 1.0, 1e-5);
    EXPECT_NEAR(std::abs(transform_at(impulse, 1.5)), 1.0, 1e-5);
    EXPECT_NEAR(std::abs(transform_at(impulse, 0.95 * K_PI)), 1.0, 1e-5);
}

TEST_P(Small_FractionalDelay, DelaysALowToneByTheAskedAmount)
{
    constexpr double K_RADIANS = 0.05;

    const std::vector<float> impulse = SushiDSP::delayed({1.0f}, GetParam(), 512);

    EXPECT_NEAR(-std::arg(transform_at(impulse, K_RADIANS)) / K_RADIANS, GetParam(), 1e-3);
}

INSTANTIATE_TEST_SUITE_P(Orders, Small_FractionalDelay,
                         ::testing::Values(0.25, 0.5, 1.4, 2.3, 3.5, 20.75));
