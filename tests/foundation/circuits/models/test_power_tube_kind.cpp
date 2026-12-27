/**************************************************************************/
/* test_power_tube_kind.cpp                                               */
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
 * @file test_power_tube_kind.cpp
 * @brief Tests the list of the power tubes a person can fit.
 * @author Mustafa Garip
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/models/power_tube_kind.hpp>

TEST(Small_PowerTubeKind, TheNamesKeepTheirPlacesBecauseAPackageHoldsThePlace)
{
    EXPECT_EQ(SushiDSP::power_tube_names(),
              (std::vector<std::string>{"EL34", "6L6GC", "KT88", "6550", "6V6GT"}));
}

TEST(Small_PowerTubeKind, AKindReadsTheFiguresUnderItsOwnName)
{
    EXPECT_STREQ(SushiDSP::power_tube_figures(SushiDSP::PowerTubeKind::Type6550).name, "6550");
}
