/**************************************************************************/
/* test_behaviour.cpp                                                     */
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
 * @file test_behaviour.cpp
 * @brief Tests what TriodeStage gives for steady inputs.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <string>

#include <gtest/gtest.h>

#include "tolerance.hpp"

#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>

#include "foundation/circuits/stages/grid_reference.hpp"

namespace
{
    using Circuit = TestSupport::GridCircuit;
    using TestSupport::divider;
    using TestSupport::K_JMC;
    using TestSupport::K_V5A;
    using TestSupport::plate_error;
    using TestSupport::reference_excursion;
    using TestSupport::reference_plate;
    using TestSupport::softplus;

    SushiDSP::TriodeStage make_stage(const Circuit& c = K_JMC)
    {
        return SushiDSP::TriodeStage(c.source_resistance, c.grid_leak_resistance, c.cathode_bias,
                                     c.gain, c.law, c.swing);
    }

    double smallest_headroom(const Circuit& c)
    {
        return std::min(c.swing.headroom_to_supply_volts, c.swing.headroom_to_bottom_volts);
    }

    /// @brief Holds a name and a DC input in volts for the rows that run the stage at one input.
    struct InputRow
    {
            const char* name;
            double input_volts;
    };

    /// @brief Names a parameterised case after its row.
    std::string name_of(const ::testing::TestParamInfo<InputRow>& info)
    {
        return info.param.name;
    }

    const InputRow kSwingInputs[] = {{"TowardTheSupply", -10.0}, {"TowardTheBottom", 10.0}};

    /// @brief Drives a stage to a DC input and returns its settled plate output.
    float settled_plate(SushiDSP::TriodeStage& stage, float input_voltage)
    {
        float output = 0.0f;
        for (int i = 0; i < 64; ++i)
        {
            output = stage.process_sample(input_voltage);
        }
        return output;
    }
} // namespace

TEST(Small_TriodeStage, TriodeStageSettlesToOneOutputForConstantInput)
{
    SushiDSP::TriodeStage stage = make_stage();
    static_cast<void>(settled_plate(stage, 0.1f));
    static_cast<void>(settled_plate(stage, 0.1f));
    const float first = stage.process_sample(0.1f);
    const float second = stage.process_sample(0.1f);

    EXPECT_TRUE(
        TestSupport::is_within(TestSupport::measure_error(first, second, plate_error(K_JMC, 0.1))));
}

TEST(Small_TriodeStage, TriodeStageIsInvertingForSmallSignal)
{
    SushiDSP::TriodeStage stage = make_stage();
    EXPECT_LT(settled_plate(stage, 0.05f), 0.0f);
}

TEST(Small_TriodeStage, TriodeStageResetForgetsThePreviousSample)
{
    SushiDSP::TriodeStage stage_a = make_stage();
    SushiDSP::TriodeStage stage_b = make_stage();

    stage_a.process_sample(1.0f);
    stage_a.reset();

    // Both stages run the same operations from the same state, so the outputs are the same float.
    EXPECT_EQ(stage_a.process_sample(0.01f), stage_b.process_sample(0.01f));
}

class Small_TriodeStageSwing : public ::testing::TestWithParam<InputRow>
{
};

TEST_P(Small_TriodeStageSwing, PlateSettlesToTheBoundedLinearAnswerInsideItsHeadroom)
{
    // The two sides differ by the swing alone. See tests/foundation/circuits/stages/test_triode_stage/README.md.
    const double input = GetParam().input_volts;
    SushiDSP::TriodeStage stage = make_stage();

    const float plate = settled_plate(stage, static_cast<float>(input));

    EXPECT_TRUE(TestSupport::is_within(TestSupport::measure_error(
        plate, reference_plate(K_JMC, input), plate_error(K_JMC, input))));
    EXPECT_LT(plate, K_JMC.swing.headroom_to_supply_volts);
    EXPECT_GT(plate, -K_JMC.swing.headroom_to_bottom_volts);
}

INSTANTIATE_TEST_SUITE_P(Sides, Small_TriodeStageSwing, ::testing::ValuesIn(kSwingInputs),
                         name_of);

TEST(Small_TriodeStage, TriodeStageCutoffIsThePlateCeiling)
{
    // Nothing holds the grid short of the ceiling. See tests/foundation/circuits/stages/test_triode_stage/README.md.
    SushiDSP::TriodeStage v5a = make_stage(K_V5A);
    const float plate = settled_plate(v5a, -30.0f);
    // The tanh sits 2 H e^(-2 z) under its ceiling at z = gain |excursion| / H.
    const double headroom = K_V5A.swing.headroom_to_supply_volts;
    const double z = K_V5A.gain * std::fabs(reference_excursion(K_V5A, -30.0)) / headroom;
    const double bound = plate_error(K_V5A, -30.0) + 2.0 * headroom * std::exp(-2.0 * z);

    EXPECT_TRUE(TestSupport::is_within(TestSupport::measure_error(plate, headroom, bound)));
    EXPECT_LE(plate, K_V5A.swing.headroom_to_supply_volts);
}

TEST(Small_TriodeStage, TriodeStageSmallSignalGainIsUnchangedByThePlateSwing)
{
    // 0.01 V through a gain of 60 is 0.6 V, less the 1 % the Rs/Rg source divider takes.
    SushiDSP::TriodeStage stage = make_stage();
    const double input = 0.01;
    const double linear = -K_JMC.gain * divider(K_JMC) * input;
    const double smallest = smallest_headroom(K_JMC);
    // tanh(z) differs from z by at most z^3 / 3, and the grid law adds a tail current of the knee's softplus below the cathode.
    const double tail_volts =
        K_JMC.source_resistance * K_JMC.law.scale_amps *
        softplus((K_JMC.cathode_bias + input * divider(K_JMC) - K_JMC.law.threshold_volts) /
                 K_JMC.law.transition_volts);
    const double bound = plate_error(K_JMC, input) +
                         std::pow(std::fabs(linear), 3.0) / (3.0 * smallest * smallest) +
                         K_JMC.gain * tail_volts;

    EXPECT_TRUE(TestSupport::is_within(TestSupport::measure_error(
        settled_plate(stage, static_cast<float>(input)), linear, bound)));
}

TEST(Small_TriodeStage, TriodeStageGridLawIsTheTriode12AX7Model)
{
    // The stage's constants are read from Triode12AX7, so the two cannot drift apart.
    EXPECT_FLOAT_EQ(SushiDSP::K_TRIODE12_AX7_GRID_CONDUCTION.scale_amps,
                    static_cast<float>(SushiDSP::Triode12AX7::K_GRID_CURRENT_SCALE));
    EXPECT_FLOAT_EQ(SushiDSP::K_TRIODE12_AX7_GRID_CONDUCTION.threshold_volts,
                    static_cast<float>(SushiDSP::Triode12AX7::K_GRID_THRESHOLD_VOLTS));
    EXPECT_FLOAT_EQ(SushiDSP::K_TRIODE12_AX7_GRID_CONDUCTION.transition_volts,
                    static_cast<float>(SushiDSP::Triode12AX7::K_GRID_TRANSITION_VOLTS));
}
