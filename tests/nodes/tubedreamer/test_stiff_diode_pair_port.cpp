/**************************************************************************/
/* test_stiff_diode_pair_port.cpp                                         */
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
 * @file test_stiff_diode_pair_port.cpp
 * @brief Tests for StiffDiodePairPort, the clip stage's port with a diode too stiff to solve.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <array>

#include <SushiDSP/foundation/circuits/models/silicon_diode.hpp>
#include <SushiDSP/nodes/tubedreamer/stiff_diode_pair_port.hpp>

namespace
{
    using SushiDSP::tube_dreamer_circuits::StiffDiodePairPort;

    constexpr std::array<double, 2> K_FIRST_VOLTAGE{0.30, -0.30};
    constexpr std::array<double, 2> K_SECOND_VOLTAGE{0.45, -0.45};
}

TEST(Small_StiffDiodePairPort, KeepsTheVoltagesOfItsLastTwoEvaluations)
{
    StiffDiodePairPort port;
    std::array<double, 2> currents{};
    std::array<std::array<double, 2>, 2> jacobian{};

    port.currents_and_jacobian(K_FIRST_VOLTAGE, currents, jacobian);
    port.currents_and_jacobian(K_SECOND_VOLTAGE, currents, jacobian);

    EXPECT_EQ(port.previous_voltage, K_FIRST_VOLTAGE);
    EXPECT_EQ(port.last_voltage, K_SECOND_VOLTAGE);
}

TEST(Small_StiffDiodePairPort, ReturnsTheCurrentsOfADiodeNineTimesStifferThanA1N914)
{
    const SushiDSP::SiliconDiode stiff{2.52e-9, 1.0, 5.0e-3};
    StiffDiodePairPort port;
    std::array<double, 2> currents{};
    std::array<std::array<double, 2>, 2> jacobian{};

    port.currents_and_jacobian(K_SECOND_VOLTAGE, currents, jacobian);

    EXPECT_DOUBLE_EQ(currents[0], stiff.current(K_SECOND_VOLTAGE[0]));
    EXPECT_DOUBLE_EQ(currents[1], stiff.current(K_SECOND_VOLTAGE[1]));
}
