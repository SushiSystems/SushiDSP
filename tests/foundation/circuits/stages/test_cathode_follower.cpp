/**************************************************************************/
/* test_cathode_follower.cpp                                              */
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
 * @file test_cathode_follower.cpp
 * @brief Tests the 12AX7 follower against the tube's textbook figures.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/stages/cathode_follower.hpp>

namespace
{
    /// @brief The data sheet's mu and plate resistance, and the follower's cathode resistor.
    constexpr double K_MU = 100.0, K_PLATE_OHMS = 62500.0, K_CATHODE_OHMS = 100.0e3;
} // namespace

TEST(Small_CathodeFollower, TheGainIsTheTubesDividerIntoItsCathodeResistor)
{
    EXPECT_NEAR(SushiDSP::K_TRIODE12_AX7_FOLLOWER.gain,
                K_MU * K_CATHODE_OHMS / (K_PLATE_OHMS + (K_MU + 1.0) * K_CATHODE_OHMS), 5.0e-4);
}

TEST(Small_CathodeFollower, TheOutputResistanceIsTheReflectedPlateBesideTheCathodeResistor)
{
    const double reflected = K_PLATE_OHMS / (K_MU + 1.0);

    EXPECT_NEAR(SushiDSP::K_TRIODE12_AX7_FOLLOWER.output_ohms,
                reflected * K_CATHODE_OHMS / (reflected + K_CATHODE_OHMS), 0.5);
}
