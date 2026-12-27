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
#include "foundation/circuits/stages/newton_overload.hpp"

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

    /// @brief Returns the plate's lowest and highest voltage under a 400 V triangle.
    std::pair<float, float> extremes_under_overload()
    {
        SushiDSP::PlateFeedbackTriodeStage stage(K_PARTS);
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

TEST(Small_PlateFeedbackTriodeStage, EverySolveOfAHardDrivenGridReachesItsRoot)
{
    SushiDSP::PlateFeedbackTriodeStage stage(K_PARTS);

    EXPECT_EQ(TestSupport::newton_caps_under_overload(stage), 0U);
}

TEST(Small_PlateFeedbackTriodeStage, AJumpFromOneEndOfTheSwingLandsWhereASettledStageStands)
{
    SushiDSP::PlateFeedbackTriodeStage jumped(K_PARTS);
    SushiDSP::PlateFeedbackTriodeStage settled(K_PARTS);
    jumped.process_sample(-400.0f);
    settled.process_sample(1.9f);

    EXPECT_NEAR(jumped.process_sample(2.0f), settled.process_sample(2.0f), 2.0e-3f);
}

TEST(Small_PlateFeedbackTriodeStage, SilenceStaysNearRestAfterReset)
{
    SushiDSP::PlateFeedbackTriodeStage stage(K_PARTS);
    SushiDSP::PlateFeedbackTriodeStage fresh(K_PARTS);
    stage.process_sample(200.0f);

    stage.reset();

    EXPECT_EQ(stage.process_sample(0.0f), fresh.process_sample(0.0f));
}
