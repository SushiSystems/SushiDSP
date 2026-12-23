/**************************************************************************/
/* test_gain_cell.cpp                                                     */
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
 * @file test_gain_cell.cpp
 * @brief Checks the cell's threshold, its ratio and its two time constants.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cmath>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/fet_limiter/gain_cell.hpp>

namespace
{
    using SushiDSP::fet_limiter::GainCell;
    using SushiDSP::fet_limiter::Settings;

    constexpr double K_RATE = 200000.0;

    /// @brief Holds an attack and a release so far apart that a held level settles by the attack.
    constexpr double K_FAST_ATTACK_S = 20.0e-6;
    constexpr double K_SLOW_RELEASE_S = 1.1;

    /// @brief Holds one over e.
    constexpr double K_ONE_TIME_CONSTANT = 0.36787944117144233;

    /// @brief Holds a cell at the rate of every case.
    GainCell cell_with(const Settings& settings)
    {
        GainCell cell;
        cell.set(settings);
        cell.prepare(K_RATE);
        return cell;
    }

    /// @brief Holds a level for a number of samples and returns the last one's loss.
    double hold(GainCell& cell, double level, int samples)
    {
        double output = level;
        for (int sample = 0; sample < samples; ++sample)
        {
            output = cell.process_sample(level);
        }
        return level / output;
    }

    /// @brief Returns the held level that is turned down by the rated 10 dB: the output stands
    /// over the threshold by the share the capacitor's volts have of the rectifier's bias.
    double rated_level(double ratio)
    {
        const double volts = (SushiDSP::fet_limiter::K_RATED_LOSS - 1.0) /
                             SushiDSP::fet_limiter::K_LOSS_PER_VOLT;
        return SushiDSP::fet_limiter::K_THRESHOLD *
               (1.0 + volts / SushiDSP::fet_limiter::rectifier_bias(ratio)) *
               SushiDSP::fet_limiter::K_RATED_LOSS;
    }

    /// @brief Returns the settled output, in decibels, for a held level.
    double settled_db(double ratio, double level)
    {
        GainCell cell = cell_with({ratio, K_FAST_ATTACK_S, K_SLOW_RELEASE_S});
        return 20.0 * std::log10(level / hold(cell, level, 20000));
    }

    /// @brief Runs a case for one ratio.
    class Small_GainCellRatio : public ::testing::TestWithParam<double>
    {
    };
} // namespace

TEST(Small_GainCell, ALevelUnderTheThresholdPassesUntouched)
{
    GainCell cell = cell_with({});

    EXPECT_EQ(hold(cell, 0.99 * SushiDSP::fet_limiter::K_THRESHOLD, 5000), 1.0);
}

TEST_P(Small_GainCellRatio, TheRatedLevelIsTurnedDownByTenDecibels)
{
    GainCell cell = cell_with({GetParam(), K_FAST_ATTACK_S, K_SLOW_RELEASE_S});

    // The release drains the capacitor by up to 4e-4 of what the attack holds it at.
    EXPECT_NEAR(20.0 * std::log10(hold(cell, rated_level(GetParam()), 20000)), 10.0, 0.01);
}

TEST_P(Small_GainCellRatio, ThereAStepOfTheInputIsDividedByTheRatio)
{
    const double level = rated_level(GetParam());
    const double input_step_db = 20.0 * std::log10(1.01 / 0.99);

    const double output_step_db =
        settled_db(GetParam(), 1.01 * level) - settled_db(GetParam(), 0.99 * level);

    EXPECT_NEAR(input_step_db / output_step_db, GetParam(), 0.005 * GetParam());
}

INSTANTIATE_TEST_SUITE_P(Ratios, Small_GainCellRatio, ::testing::Values(4.0, 8.0, 12.0, 20.0),
                         [](const ::testing::TestParamInfo<double>& info)
                         {
                             return "To" + std::to_string(static_cast<unsigned>(info.param));
                         });

TEST(Small_GainCell, ASmallStepSettlesWithTheAttackTime)
{
    const double attack_s = 800.0e-6;
    const double level = rated_level(4.0);
    GainCell cell = cell_with({4.0, attack_s, K_SLOW_RELEASE_S});
    const double before = hold(cell, level, 20000);

    const double on_the_way = hold(cell, 1.01 * level, static_cast<int>(attack_s * K_RATE));
    const double after = hold(cell, 1.01 * level, 20000);

    // The step is one part in a hundred, and so is what the straight line misses of the curve.
    EXPECT_NEAR((after - on_the_way) / (after - before), K_ONE_TIME_CONSTANT, 0.01);
}

TEST(Small_GainCell, TheTurnDownEmptiesWithTheReleaseTime)
{
    const double release_s = 0.05;
    GainCell cell = cell_with({4.0, K_FAST_ATTACK_S, release_s});
    const double held = hold(cell, 1.0, 20000) - 1.0;

    const double left = hold(cell, 1.0e-6, static_cast<int>(release_s * K_RATE)) - 1.0;

    // The step of the release is a ten-thousandth of its time constant.
    EXPECT_NEAR(left / held, K_ONE_TIME_CONSTANT, 1.0e-4);
}

TEST(Small_GainCell, AResetForgetsTheLoudSignal)
{
    GainCell cell = cell_with({});
    hold(cell, 1.0, 1000);

    cell.reset();

    EXPECT_EQ(cell.process_sample(0.05), 0.05);
}
