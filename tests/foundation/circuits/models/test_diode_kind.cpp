/**************************************************************************/
/* test_diode_kind.cpp                                                    */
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
 * @file test_diode_kind.cpp
 * @brief Tests the clipping diodes a person can fit against their data sheets.
 * @author Mustafa Garip
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/models/diode_kind.hpp>

namespace
{
    using SushiDSP::DiodeKind;

    /// @brief One diode and the forward voltage its data sheet gives at one milliampere.
    struct DiodeRow
    {
            const char* name;   ///< The name a failure is reported under.
            DiodeKind kind;     ///< The diode.
            double least_volts; ///< The low end of the sheet's spread.
            double most_volts;  ///< The high end.
    };

    const DiodeRow K_DIODE_ROWS[] = {
        {"1N914", DiodeKind::Type1N914, 0.55, 0.65},
        {"1N4007", DiodeKind::Type1N4007, 0.50, 0.62},
        {"1N34A", DiodeKind::Type1N34A, 0.20, 0.35},
        {"RedLed", DiodeKind::RedLed, 1.60, 1.80},
    };

    class Small_DiodeKind : public ::testing::TestWithParam<DiodeRow>
    {
    };
} // namespace

TEST_P(Small_DiodeKind, OneMilliampereDropsWhatTheDataSheetGives)
{
    const DiodeRow& row = GetParam();
    const SushiDSP::SiliconDiode diode = SushiDSP::diode_of(row.kind);

    EXPECT_LT(diode.current(row.least_volts), 1.0e-3);
    EXPECT_GT(diode.current(row.most_volts), 1.0e-3);
}

INSTANTIATE_TEST_SUITE_P(Sheets, Small_DiodeKind, ::testing::ValuesIn(K_DIODE_ROWS),
                         [](const auto& row)
                         {
                             return std::string(row.param.name);
                         });

TEST(Small_DiodeNames, TheyKeepTheirPlacesBecauseAPackageHoldsThePlace)
{
    EXPECT_EQ(SushiDSP::diode_names(),
              (std::vector<std::string>{"1N914", "1N4007", "1N34A germanium", "Red LED"}));
}
