/**************************************************************************/
/* test_triode_kind.cpp                                                   */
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
 * @file test_triode_kind.cpp
 * @brief Tests the preamplifier tubes a person can fit against their data sheets.
 * @author Mustafa Garip
 */

#include <array>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/models/triode_kind.hpp>

namespace
{
    using SushiDSP::TriodeKind;

    /// @brief How far a five-figure law may stand from a sheet's printed typical value.
    constexpr double K_SHEET_SHARE = 0.15;

    /// @brief One row of a triode's data sheet, typical operation.
    struct TriodeRow
    {
            const char* name;     ///< The name a failure is reported under.
            TriodeKind kind;      ///< The tube.
            double plate_volts;   ///< Va.
            double grid_volts;    ///< Vg.
            double plate_amps;    ///< Ia.
            double siemens;       ///< gm.
            double amplification; ///< mu.
    };

    const TriodeRow K_TRIODE_ROWS[] = {
        {"5751At250", TriodeKind::Type5751, 250.0, -3.0, 1.0e-3, 1.2e-3, 70.0},
        {"5751At100", TriodeKind::Type5751, 100.0, -1.0, 0.8e-3, 1.2e-3, 70.0},
        {"12AT7At250", TriodeKind::Type12AT7, 250.0, -2.0, 10.0e-3, 5.5e-3, 60.0},
        {"12AT7At100", TriodeKind::Type12AT7, 100.0, -1.0, 3.7e-3, 4.0e-3, 60.0},
        {"12AY7At250", TriodeKind::Type12AY7, 250.0, -4.0, 3.0e-3, 1.75e-3, 40.0},
        {"12AU7At250", TriodeKind::Type12AU7, 250.0, -8.5, 10.5e-3, 2.2e-3, 17.0},
        {"12AU7At100", TriodeKind::Type12AU7, 100.0, 0.0, 11.8e-3, 3.1e-3, 19.5},
    };

    class Small_TriodeKind : public ::testing::TestWithParam<TriodeRow>
    {
    };
} // namespace

TEST_P(Small_TriodeKind, TheLawMeetsTheDataSheetsTypicalOperation)
{
    const TriodeRow& row = GetParam();
    const SushiDSP::KorenTriode tube(SushiDSP::triode_figures(row.kind).law);
    std::array<double, 2> currents{};
    std::array<std::array<double, 2>, 2> slopes{};
    tube.current_and_jacobian({row.grid_volts, row.plate_volts}, currents, slopes);

    EXPECT_NEAR(currents[1], row.plate_amps, K_SHEET_SHARE * row.plate_amps);
    EXPECT_NEAR(slopes[1][0], row.siemens, K_SHEET_SHARE * row.siemens);
    EXPECT_NEAR(slopes[1][0] / slopes[1][1], row.amplification, K_SHEET_SHARE * row.amplification);
}

INSTANTIATE_TEST_SUITE_P(Sheets, Small_TriodeKind, ::testing::ValuesIn(K_TRIODE_ROWS),
                         [](const auto& row)
                         {
                             return std::string(row.param.name);
                         });

TEST(Small_TriodeNames, TheyKeepTheirPlacesBecauseAPackageHoldsThePlace)
{
    EXPECT_EQ(SushiDSP::triode_names(),
              (std::vector<std::string>{"12AX7", "5751", "12AT7", "12AY7", "12AU7"}));
}
