/**************************************************************************/
/* test_plate_feedback_triode_stage.cpp                                   */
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
 * @file test_plate_feedback_triode_stage.cpp
 * @brief Tests the 12AX7 stage closed by plate feedback.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <utility>

#include <SushiDSP/foundation/circuits/stages/plate_feedback_triode_stage.hpp>

#include "../sine_gain.hpp"
#include "foundation/circuits/stages/grid_reference.hpp"

namespace
{
    constexpr double K_RATE = 96000.0;

    /// @brief 100 kilohms into the grid, 1 megohm to ground, 470 kilohms from the plate.
    constexpr SushiDSP::PlateFeedbackComponents K_PARTS{
        {300.0, 100.0e3, 1500.0, 0.0}, 100.0e3, 1.0e6, 470.0e3, true};

    /// @brief Returns the tube's transfer without the feedback.
    SushiDSP::TriodeTransfer open_transfer()
    {
        return SushiDSP::solve_triode_transfer(
            K_PARTS.circuit, SushiDSP::solve_triode_operating_point(K_PARTS.circuit), 0.0);
    }

    /// @brief Solves the grid and the plate for one input by bisection, in double.
    double reference_plate(double source_volts)
    {
        const SushiDSP::GridConductionLaw& law = SushiDSP::K_TRIODE12_AX7_GRID_CONDUCTION;
        const SushiDSP::TriodeTransfer tube = open_transfer();
        double low = -1000.0;
        double high = 1000.0;
        for (int step = 0; step < 64; ++step)
        {
            const double grid = 0.5 * (low + high);
            const double plate = tube.plate_swing.bound(-static_cast<double>(tube.gain) * grid);
            const double amps =
                (grid - source_volts) / K_PARTS.input_ohms + grid / K_PARTS.grid_leak_ohms +
                (grid - plate) / K_PARTS.feedback_ohms +
                law.scale_amps * TestSupport::softplus((grid + tube.conduction_bias_volts -
                                                        law.threshold_volts) /
                                                       law.transition_volts);
            (amps > 0.0 ? high : low) = grid;
        }
        return tube.plate_swing.bound(-static_cast<double>(tube.gain) * 0.5 * (low + high));
    }

    /// @brief Returns the plate's lowest and highest voltage under a 400 V triangle.
    std::pair<float, float> extremes_under_overload()
    {
        const SushiDSP::PlateFeedbackTriodeStage stage(K_PARTS);
        std::pair<float, float> seen{0.0f, 0.0f};
        for (int step = 0; step < 4000; ++step)
        {
            const float phase = 0.01f * static_cast<float>(step % 400);
            const float plate = stage.process_sample(400.0f * (std::fabs(phase - 2.0f) - 1.0f));
            seen = {std::min(seen.first, plate), std::max(seen.second, plate)};
        }
        return seen;
    }
} // namespace

TEST(Small_PlateFeedbackTriodeStage, TheClosedLoopGainBalancesTheGridsCurrents)
{
    // Kirchhoff at the grid: the input's current equals the leak's and the feedback's.
    const double gain = open_transfer().gain;
    const double expected = gain / (1.0 + 100.0e3 / 1.0e6 + (1.0 + gain) * 100.0e3 / 470.0e3);

    EXPECT_NEAR(SushiDSP::PlateFeedbackTriodeStage(K_PARTS).closed_loop_gain() / expected, 1.0,
                1.0e-6);
}

TEST(Small_PlateFeedbackTriodeStage, ASmallSignalSeesTheClosedLoopGain)
{
    SushiDSP::PlateFeedbackTriodeStage stage(K_PARTS);

    EXPECT_NEAR(TestSupport::sine_gain(stage, K_RATE, 1000.0, 0.001, 0.05) /
                    stage.closed_loop_gain(),
                1.0, 2.0e-3);
}

TEST(Small_PlateFeedbackTriodeStage, AnOverloadedPlateStaysInsideItsSwingAndReachesBothEnds)
{
    const SushiDSP::PlateSwing swing = open_transfer().plate_swing;

    const auto [lowest, highest] = extremes_under_overload();

    EXPECT_GE(lowest, -swing.headroom_to_bottom_volts);
    EXPECT_LE(highest, swing.headroom_to_supply_volts);
    EXPECT_LT(lowest, -0.95f * swing.headroom_to_bottom_volts);
    EXPECT_GT(highest, 0.95f * swing.headroom_to_supply_volts);
}

class Small_PlateFeedbackTriodeStageInput : public ::testing::TestWithParam<float>
{
};

TEST_P(Small_PlateFeedbackTriodeStageInput, ThePlateSolvesKirchhoffsLawAtTheGrid)
{
    const SushiDSP::PlateFeedbackTriodeStage stage(K_PARTS);
    const double expected = reference_plate(GetParam());

    // The table's own error, twice what it is held to between its knots, and the output's cast.
    const SushiDSP::PlateSwing swing = open_transfer().plate_swing;
    const double bound =
        2.0 * SushiDSP::TabulatedTransfer::K_RELATIVE_ERROR *
            std::min(swing.headroom_to_supply_volts, swing.headroom_to_bottom_volts) +
        2.0 * TestSupport::kU * std::fabs(expected);
    EXPECT_NEAR(stage.process_sample(GetParam()), expected, bound);
}

INSTANTIATE_TEST_SUITE_P(Inputs, Small_PlateFeedbackTriodeStageInput,
                         ::testing::Values(-300.0f, -20.0f, -2.0f, 0.0f, 0.5f, 2.0f, 20.0f, 300.0f));
