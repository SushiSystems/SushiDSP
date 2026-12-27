/**************************************************************************/
/* test_long_tailed_pair_circuit.cpp                                      */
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
 * @file test_long_tailed_pair_circuit.cpp
 * @brief Tests a phase inverter built from its resistors.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/stages/long_tailed_pair_circuit.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_operating_point.hpp>

namespace
{
    /// @brief 82 and 100 kilohm plates over 470 ohms and a 10 kilohm tail under 300 V.
    constexpr SushiDSP::LongTailedPairCircuit K_CIRCUIT{300.0,  82.0e3, 100.0e3, 220.0e3, 470.0,
                                                        10.0e3, 1000.0, 1.0e6,   1000.0,  1.0e6};
} // namespace

TEST(Small_LongTailedPairCircuit, TheSharedResistorsCarryBothHalvesCurrent)
{
    // One half sees the shared resistors twice over, the half-circuit of a balanced pair.
    const SushiDSP::TriodeOperatingPoint half =
        SushiDSP::solve_triode_operating_point({300.0, 91.0e3 + 20.0e3, 940.0, 0.0});
    const double loop = half.amplification_factor / half.plate_resistance_ohms * 10470.0;

    EXPECT_NEAR(SushiDSP::make_long_tailed_pair(K_CIRCUIT).cathode_coupling(),
                loop / (1.0 + 2.0 * loop), 1.0e-6);
}

TEST(Small_LongTailedPairCircuit, TheTwoPlatesMoveApart)
{
    SushiDSP::LongTailedPair pair = SushiDSP::make_long_tailed_pair(K_CIRCUIT);

    pair.process_sample(0.05f, 0.0f);
    const SushiDSP::LongTailedPair::Plates plates = pair.process_sample(0.05f, 0.0f);

    EXPECT_LT(plates.a, 0.0f);
    EXPECT_GT(plates.b, 0.0f);
}
