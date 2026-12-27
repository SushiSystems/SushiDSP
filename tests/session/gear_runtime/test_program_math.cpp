/**************************************************************************/
/* test_program_math.cpp                                                  */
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
 * @file test_program_math.cpp
 * @brief Tests the guest's mathematics against the standard library's.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/session/gear_runtime/program_math.hpp>

namespace
{
    namespace Programs = SushiDSP::Programs;

    using Function = double (*)(double);

    /// @brief One function, the standard library's, and where they are compared.
    struct Compared
    {
            const char* name;  ///< The name a failure is reported under.
            Function guest;    ///< The guest's function.
            Function standard; ///< The oracle.
            double lowest;     ///< The left end of the range.
            double highest;    ///< The right end.
    };

    /// @brief Returns the largest difference over the range, relative to values above one.
    double largest_error(const Compared& row)
    {
        constexpr int K_POINTS = 20000;
        double worst = 0.0;
        for (int point = 0; point <= K_POINTS; ++point)
        {
            const double value =
                row.lowest + (row.highest - row.lowest) * point / static_cast<double>(K_POINTS);
            const double expected = row.standard(value);
            const double error = std::abs(row.guest(value) - expected);
            worst = std::max(worst, error / std::max(1.0, std::abs(expected)));
        }
        return worst;
    }

    class Small_ProgramMath : public ::testing::TestWithParam<Compared>
    {
    };
} // namespace

TEST_P(Small_ProgramMath, AFunctionAgreesWithTheStandardLibrary)
{
    EXPECT_LT(largest_error(GetParam()), 1.0e-12);
}

INSTANTIATE_TEST_SUITE_P(
    Rows, Small_ProgramMath,
    ::testing::Values(
        Compared{"exponential_near_one", Programs::exponential, std::exp, -2.0, 2.0},
        Compared{"exponential_far", Programs::exponential, std::exp, -600.0, 600.0},
        Compared{"logarithm_small", Programs::logarithm, std::log, 1.0e-6, 2.0},
        Compared{"logarithm_large", Programs::logarithm, std::log, 2.0, 1.0e9},
        Compared{"sine", Programs::sine, std::sin, -1000.0, 1000.0},
        Compared{"cosine", Programs::cosine, std::cos, -1000.0, 1000.0},
        Compared{"hyperbolic_tangent_near", Programs::hyperbolic_tangent, std::tanh, -0.1, 0.1},
        Compared{"hyperbolic_tangent_far", Programs::hyperbolic_tangent, std::tanh, -30.0, 30.0},
        Compared{"arc_tangent_near", Programs::arc_tangent, std::atan, -1.5, 1.5},
        Compared{"arc_tangent_far", Programs::arc_tangent, std::atan, -1.0e4, 1.0e4}),
    [](const auto& row)
    {
        return std::string(row.param.name);
    });

TEST(Small_ProgramMathLimits, AnExponentPastTheRangeStaysFinite)
{
    EXPECT_TRUE(std::isfinite(Programs::exponential(1.0e9)));
    EXPECT_GT(Programs::exponential(-1.0e9), 0.0);
}

TEST(Small_ProgramMathLimits, TheLogarithmOfNothingIsAFloor)
{
    EXPECT_EQ(Programs::logarithm(0.0), -700.0);
    EXPECT_EQ(Programs::logarithm(-1.0), -700.0);
}

TEST(Small_ProgramMathLimits, TwentyDecibelsAreTenTimes)
{
    EXPECT_NEAR(Programs::gain_of_decibels(20.0), 10.0, 1.0e-12);
}

TEST(Small_ProgramMathLimits, APowerAgreesWithTheStandardLibrary)
{
    EXPECT_NEAR(Programs::power(2.5, 1.7), std::pow(2.5, 1.7), 1.0e-12);
    EXPECT_EQ(Programs::power(-2.0, 2.0), 0.0);
}
