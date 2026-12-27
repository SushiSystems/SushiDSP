/**************************************************************************/
/* test_absent_parts.cpp                                                  */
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
 * @file test_absent_parts.cpp
 * @brief Tests the values that stand for parts a circuit does not have.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/networks/absent_parts.hpp>

TEST(Small_AbsentParts, APartTheCircuitHasKeepsItsValue)
{
    EXPECT_EQ(SushiDSP::present_series_ohms(470.0e3), 470.0e3);
    EXPECT_EQ(SushiDSP::present_shunt_ohms(1.0e6), 1.0e6);
    EXPECT_EQ(SushiDSP::present_farads(22.0e-9), 22.0e-9);
}

TEST(Small_AbsentParts, AnAbsentPartIsAWireInSeriesAndAnOpenCircuitToGround)
{
    // Against the 1 kilohm to 10 megohms of an amplifier, each is under a thousandth.
    EXPECT_LE(SushiDSP::present_series_ohms(0.0), 1.0);
    EXPECT_GE(SushiDSP::present_shunt_ohms(0.0), 1.0e10);
    EXPECT_LE(SushiDSP::present_farads(0.0), 1.0e-15);
}
