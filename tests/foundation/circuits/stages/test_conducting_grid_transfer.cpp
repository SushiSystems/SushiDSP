/**************************************************************************/
/* test_conducting_grid_transfer.cpp                                      */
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
 * @file test_conducting_grid_transfer.cpp
 * @brief Tests the closed forms of a stage with a conducting grid.
 * @author Mustafa Garip
 */

#include <cmath>
#include <string>

#include <gtest/gtest.h>

#include "tolerance.hpp"

#include <SushiDSP/foundation/circuits/stages/conducting_grid_transfer.hpp>

#include "foundation/circuits/stages/grid_reference.hpp"

namespace
{
    using TestSupport::GridCircuit;
    using TestSupport::K_EL34;
    using TestSupport::K_JMC;

    /// @brief Holds a name and an input in volts.
    struct InputRow
    {
            const char* name;
            double input_volts;
    };

    const InputRow K_INPUT_ROWS[] = {
        {"MinusThirty", -30.0}, {"MinusThree", -3.0}, {"MinusOneTenth", -0.1}, {"OneTenth", 0.1},
        {"OnePointFive", 1.5},  {"Two", 2.0},         {"TwoPointFive", 2.5},   {"Three", 3.0},
        {"Eight", 8.0},         {"Thirty", 30.0}};

    /// @brief Holds a circuit and an excursion in transition widths from its knee.
    struct KneeRow
    {
            const char* name;
            const GridCircuit* circuit;
            double transitions;
    };

    const KneeRow K_KNEE_ROWS[] = {
        {"JmcMinusForty", &K_JMC, -40.0}, {"JmcMinusFive", &K_JMC, -5.0},
        {"JmcAtTheKnee", &K_JMC, 0.0},    {"JmcPlusFive", &K_JMC, 5.0},
        {"El34MinusForty", &K_EL34, -40.0}, {"El34AtTheKnee", &K_EL34, 0.0},
        {"El34PlusFive", &K_EL34, 5.0},
    };

    /// @brief Names a case after its row.
    template <typename Row> std::string name_of(const ::testing::TestParamInfo<Row>& info)
    {
        return info.param.name;
    }

    /// @brief Expects a slope to match a centred difference to a millionth of it.
    void expect_slope(double slope, double difference)
    {
        EXPECT_NEAR(slope, difference, 1.0e-6 * std::fabs(difference) + 1.0e-6);
    }
} // namespace

class Small_ConductingGridTransferInput : public ::testing::TestWithParam<InputRow>
{
};

TEST_P(Small_ConductingGridTransferInput, TheInputOfTheSolvedGridIsTheInputItWasSolvedFor)
{
    // A bisection of Kirchhoff's law is the oracle. See tests/foundation/circuits/stages/README.md.
    const double input = GetParam().input_volts;
    const double excursion = TestSupport::reference_excursion(K_JMC, input);

    EXPECT_TRUE(TestSupport::is_within(TestSupport::measure_error(
        TestSupport::transfer_of(K_JMC).at(excursion).input_volts, input,
        TestSupport::reference_grid_bound(K_JMC, input, excursion))));
}

INSTANTIATE_TEST_SUITE_P(Inputs, Small_ConductingGridTransferInput,
                         ::testing::ValuesIn(K_INPUT_ROWS), name_of<InputRow>);

class Small_ConductingGridTransferSlope : public ::testing::TestWithParam<KneeRow>
{
};

TEST_P(Small_ConductingGridTransferSlope, BothSlopesAreTheDerivativesOfWhatTheyBelongTo)
{
    constexpr double K_STEP = 1.0e-5;
    const GridCircuit& c = *GetParam().circuit;
    const SushiDSP::ConductingGridTransfer transfer = TestSupport::transfer_of(c);
    const double excursion = static_cast<double>(c.law.threshold_volts) - c.cathode_bias +
                             GetParam().transitions * c.law.transition_volts;

    const SushiDSP::StagePoint low = transfer.at(excursion - K_STEP);
    const SushiDSP::StagePoint middle = transfer.at(excursion);
    const SushiDSP::StagePoint high = transfer.at(excursion + K_STEP);

    expect_slope(middle.input_slope, (high.input_volts - low.input_volts) / (2.0 * K_STEP));
    expect_slope(middle.output_slope, (high.output_volts - low.output_volts) /
                                          (high.input_volts - low.input_volts));
}

INSTANTIATE_TEST_SUITE_P(Knee, Small_ConductingGridTransferSlope,
                         ::testing::ValuesIn(K_KNEE_ROWS), name_of<KneeRow>);

TEST(Small_ConductingGridTransfer, TheOutputStandsAtItsHeadroomAtBothEnds)
{
    const SushiDSP::ConductingGridTransfer transfer = TestSupport::transfer_of(K_JMC);

    EXPECT_NEAR(transfer.at(transfer.lowest_excursion_volts()).output_volts,
                K_JMC.swing.headroom_to_supply_volts, 1.0e-6);
    EXPECT_NEAR(transfer.at(transfer.highest_excursion_volts()).output_volts,
                -K_JMC.swing.headroom_to_bottom_volts, 1.0e-6);
}
