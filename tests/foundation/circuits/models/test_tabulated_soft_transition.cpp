/**************************************************************************/
/* test_tabulated_soft_transition.cpp                                     */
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
 * @file test_tabulated_soft_transition.cpp
 * @brief Tests the tabulated softplus pair against the closed form.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/models/soft_transition.hpp>
#include <SushiDSP/foundation/circuits/models/tabulated_soft_transition.hpp>

namespace
{
    /// @brief The softplus pair at one argument.
    struct Pair
    {
            double softplus = 0.0; ///< The value.
            double logistic = 0.0; ///< The slope.
    };

    /// @brief Returns the pair the table gives.
    Pair tabulated(double t)
    {
        Pair pair;
        SushiDSP::models::tabulated_softplus_and_logistic(t, pair.softplus, pair.logistic);
        return pair;
    }

    /// @brief Returns the largest distance from the closed form over [-45, 35], at steps that share
    /// no point with the table's knots.
    Pair largest_error()
    {
        Pair worst;
        for (double t = -45.0; t < 35.0; t += 0.00317)
        {
            Pair exact;
            SushiDSP::models::softplus_and_logistic(t, exact.softplus, exact.logistic);
            const Pair read = tabulated(t);
            worst.softplus = std::max(worst.softplus, std::fabs(read.softplus - exact.softplus));
            worst.logistic = std::max(worst.logistic, std::fabs(read.logistic - exact.logistic));
        }
        return worst;
    }
} // namespace

TEST(Small_TabulatedSoftTransition, ThePairStaysWithinItsBoundOfTheClosedForm)
{
    const Pair error = largest_error();

    // h^6 / 46080 times the largest sixth derivative, 1/4, at a spacing of 1/8.
    EXPECT_LT(error.softplus, 1.0e-10);
    EXPECT_LT(error.logistic, 1.0e-9);
}

TEST(Small_TabulatedSoftTransition, ASmallArgumentKeepsItsRelativeAccuracy)
{
    EXPECT_NEAR(tabulated(-20.03).softplus / std::exp(-20.03), 1.0, 1.0e-8);
}

TEST(Small_TabulatedSoftTransition, TheTableEndsWhereSoftplusIsNothingOrTheArgument)
{
    EXPECT_EQ(tabulated(-1.0e9).softplus, 0.0);
    EXPECT_EQ(tabulated(1.0e9).softplus, 1.0e9);
    EXPECT_EQ(tabulated(1.0e9).logistic, 1.0);
}
