/**************************************************************************/
/* test_cabinet_acoustics.cpp                                             */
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
 * @file test_cabinet_acoustics.cpp
 * @brief Tests the acoustic functions the computed cabinet is made of.
 * @author Mustafa Garip
 */

#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>

#include "tolerance.hpp"

namespace
{
    namespace Acoustics = SushiDSP::Acoustics;

    /// @brief Bounds a value against a table printed to ten digits.
    constexpr double K_TABLE_BOUND = 1.0e-7;

    /// @brief Bounds a limit formula at ka = 0.02, whose next term is of the order (ka)^2.
    constexpr double K_LIMIT_BOUND = 0.01;

    /// @brief Holds one argument with the two functions' values.
    struct BesselRow
    {
            const char* name;
            double x;
            double order_0;
            double order_1;
    };

    class Small_CabinetAcousticsBessel : public ::testing::TestWithParam<BesselRow>
    {
    };

    /// @brief Expects a value within a relative bound.
    void expect_within(double computed, double reference, double bound)
    {
        EXPECT_TRUE(
            TestSupport::is_within(TestSupport::measure_error(computed, reference, bound, 1.0)))
            << computed << " against " << reference;
    }
} // namespace

TEST_P(Small_CabinetAcousticsBessel, BesselFunctionsMatchThePrintedTable)
{
    const BesselRow row = GetParam();

    expect_within(Acoustics::bessel_j0(row.x), row.order_0, K_TABLE_BOUND);
    expect_within(Acoustics::bessel_j1(row.x), row.order_1, K_TABLE_BOUND);
}

/// Abramowitz and Stegun, table 9.1.
INSTANTIATE_TEST_SUITE_P(Arguments, Small_CabinetAcousticsBessel,
                         ::testing::Values(BesselRow{"Zero", 0.0, 1.0, 0.0},
                                           BesselRow{"One", 1.0, 0.7651976866, 0.4400505857},
                                           BesselRow{"Five", 5.0, -0.1775967713, -0.3275791376},
                                           BesselRow{"Ten", 10.0, -0.2459357645, 0.0434727462}),
                         [](const ::testing::TestParamInfo<BesselRow>& row)
                         {
                             return std::string(row.param.name);
                         });

TEST(Small_CabinetAcoustics, ASmallPistonCarriesTheAirMassOfItsSize)
{
    // The mass of air on one face is 8/3 rho a^3, spread over pi a^2.
    const double radius = 0.1;
    const double hz = 0.02 * Acoustics::K_SOUND_SPEED / (2.0 * Acoustics::K_PI * radius);
    const double speed = 2.0 * Acoustics::K_PI * hz;

    const double mass = Acoustics::piston_impedance(radius, hz).imag() / speed;

    const double expected = 8.0 * Acoustics::K_AIR_DENSITY * radius / (3.0 * Acoustics::K_PI);
    expect_within(mass / expected, 1.0, K_LIMIT_BOUND);
}

TEST(Small_CabinetAcoustics, ASmallPistonRadiatesHalfTheSquareOfItsWavenumber)
{
    // The resistance of one face is rho c (ka)^2 / 2.
    const double radius = 0.1;
    const double hz = 0.02 * Acoustics::K_SOUND_SPEED / (2.0 * Acoustics::K_PI * radius);

    const double resistance = Acoustics::piston_impedance(radius, hz).real();

    const double expected = 0.5 * 0.02 * 0.02 * Acoustics::K_AIR_DENSITY * Acoustics::K_SOUND_SPEED;
    expect_within(resistance / expected, 1.0, K_LIMIT_BOUND);
}
