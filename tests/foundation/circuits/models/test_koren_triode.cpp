/**************************************************************************/
/* test_koren_triode.cpp                                                  */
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
 * @file test_koren_triode.cpp
 * @brief Tests Koren's plate law where its softplus and its knee drop out.
 * @author Mustafa Garip
 */

#include <array>
#include <cmath>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/models/koren_triode.hpp>

namespace
{
    /// @brief A tube of amplification 10 whose knee is at 0 V and whose drive is so sharp that the
    /// law is 2 (Vpk / 10 + Vgk)^1.5 / 1000.
    constexpr SushiDSP::KorenTriode K_SHARP({10.0, 1.5, 1000.0, 1000.0, 0.0});

    /// @brief Holds the plate's branch and its slopes at one point.
    struct Plate
    {
            double current;    ///< The plate current.
            double grid_slope; ///< How it follows the grid.
            double own_slope;  ///< How it follows the plate.
    };

    /// @brief Evaluates the sharp tube.
    Plate plate_at(double grid_volts, double plate_volts)
    {
        std::array<double, 2> currents{};
        std::array<std::array<double, 2>, 2> slopes{};
        K_SHARP.current_and_jacobian({grid_volts, plate_volts}, currents, slopes);
        return {currents[1], slopes[1][0], slopes[1][1]};
    }
} // namespace

TEST(Small_KorenTriode, ItsCurrentIsTheThreeHalvesPowerOfItsDrive)
{
    // 200 V over 10 is 20 V at the grid, and 2 V less with the grid at -2 V.
    EXPECT_NEAR(plate_at(0.0, 200.0).current, 2.0 * std::pow(20.0, 1.5) / 1000.0, 1.0e-12);
    EXPECT_NEAR(plate_at(-2.0, 200.0).current, 2.0 * std::pow(18.0, 1.5) / 1000.0, 1.0e-12);
}

TEST(Small_KorenTriode, ItsAmplificationIsTheOneItWasGiven)
{
    const Plate plate = plate_at(-2.0, 200.0);

    EXPECT_NEAR(plate.grid_slope / plate.own_slope, 10.0, 1.0e-9);
}

TEST(Small_KorenTriode, AGridPastTheAmplificationCutsItOff)
{
    // 200 V over an amplification of 10 is cut off at -20 V.
    EXPECT_LT(plate_at(-21.0, 200.0).current, 1.0e-6 * plate_at(0.0, 200.0).current);
}
