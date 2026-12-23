/**************************************************************************/
/* test_program_eq_circuit.cpp                                            */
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
 * @file test_program_eq_circuit.cpp
 * @brief Checks the network's response against gains worked out on paper.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cmath>
#include <complex>
#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/program_eq/program_eq_circuit.hpp>

namespace
{
    using SushiDSP::program_eq::Knobs;
    using SushiDSP::program_eq::Network;
    using SushiDSP::program_eq::Switches;

    constexpr double K_RATE = 48000.0;

    /// @brief Holds 36 of the slowest time constant of the 60 Hz place, 10 kOhm by 470 nF.
    constexpr std::size_t K_LENGTH = 8192;

    /// @brief Bounds a gain's error in decibels: each of the four tracks a signal crosses ends in
    /// one ohm, 0.1 % of the 1 kOhm the output stands on.
    constexpr double K_BOUND_DB = 0.05;

    /// @brief Returns the network's gain at a frequency, from its answer to one unit sample.
    double gain_db(const Switches& switches, const Knobs& knobs, double frequency_hz)
    {
        Network network;
        EXPECT_TRUE(network.prepare(switches, knobs, K_RATE));
        const double radians = 2.0 * 3.14159265358979323846 * frequency_hz / K_RATE;
        std::complex<double> sum = 0.0;
        for (std::size_t sample = 0; sample < K_LENGTH; ++sample)
        {
            sum += network.process_sample(sample == 0 ? 1.0 : 0.0) *
                   std::polar(1.0, -radians * static_cast<double>(sample));
        }
        return 20.0 * std::log10(std::abs(sum));
    }

    /// @brief Returns the controls at rest, with one of them turned.
    Knobs with(double Knobs::*control, double turn)
    {
        Knobs knobs;
        knobs.*control = turn;
        return knobs;
    }

    /// @brief Returns both low controls fully up.
    Knobs both_low_controls()
    {
        Knobs knobs;
        knobs.low_boost = 1.0;
        knobs.low_cut = 1.0;
        return knobs;
    }

    /// @brief Names a case after the place of its switch.
    std::string place_name(const ::testing::TestParamInfo<std::size_t>& info)
    {
        return "Place" + std::to_string(info.param);
    }
} // namespace

TEST(Small_ProgramEqNetwork, AtRestItIsFlat)
{
    EXPECT_NEAR(gain_db({}, {}, 40.0), 0.0, K_BOUND_DB);
    EXPECT_NEAR(gain_db({}, {}, 1000.0), 0.0, K_BOUND_DB);
    EXPECT_NEAR(gain_db({}, {}, 15000.0), 0.0, K_BOUND_DB);
}

TEST(Small_ProgramEqNetwork, TheFullLowBoostLiftsTheBottomByFifteenDecibels)
{
    // 11 * (1 k + 10 k) / (10 k + 1 k + 10 k) = 5.7619, which is 15.21 dB.
    EXPECT_NEAR(gain_db({}, with(&Knobs::low_boost, 1.0), 0.0), 15.21, K_BOUND_DB);
}

TEST(Small_ProgramEqNetwork, TheFullLowCutTakesTwentyDecibelsOffTheBottom)
{
    // 11 * 1 k / (100 k + 10 k + 1 k) = 0.0991, which is -20.08 dB.
    EXPECT_NEAR(gain_db({}, with(&Knobs::low_cut, 1.0), 0.0), -20.08, K_BOUND_DB);
}

TEST(Small_ProgramEqNetwork, BoostAndCutTogetherLeaveTheBottomFlatAndDipAboveIt)
{
    // 11 * 11 k / 121 k = 1 at 0 Hz; with the high cut's 18 nF beside the 470 nF it is -5.29 dB.
    EXPECT_NEAR(gain_db({}, both_low_controls(), 0.0), 0.0, K_BOUND_DB);
    EXPECT_NEAR(gain_db({}, both_low_controls(), 164.0), -5.29, K_BOUND_DB);
}

/// @brief Runs a case for one place of the high boost's switch.
class Small_ProgramEqHighBoost : public ::testing::TestWithParam<std::size_t>
{
};

TEST_P(Small_ProgramEqHighBoost, TheSharpBoostPeaksByItsFullHeightAtTheFrequencyChosen)
{
    Switches switches;
    switches.high = GetParam();
    Knobs knobs = with(&Knobs::high_boost, 1.0);
    knobs.bandwidth = 0.0;

    // The coil and its capacitor cancel, so 470 Ohm shunts the 10 k: 11 / 1.4489 is 17.61 dB.
    EXPECT_NEAR(gain_db(switches, knobs, SushiDSP::program_eq::K_HIGH_HZ[GetParam()]), 17.61,
                K_BOUND_DB);
}

TEST_P(Small_ProgramEqHighBoost, TheBroadBoostPeaksLowerAtTheSameFrequency)
{
    Switches switches;
    switches.high = GetParam();
    Knobs knobs = with(&Knobs::high_boost, 1.0);
    knobs.bandwidth = 1.0;

    // With the 2.2 k of the bandwidth control in the branch: 11 / 3.1073 is 10.98 dB.
    EXPECT_NEAR(gain_db(switches, knobs, SushiDSP::program_eq::K_HIGH_HZ[GetParam()]), 10.98,
                K_BOUND_DB);
}

INSTANTIATE_TEST_SUITE_P(Places, Small_ProgramEqHighBoost,
                         ::testing::Range<std::size_t>(0, SushiDSP::program_eq::K_HIGH_HZ.size()),
                         place_name);

/// @brief Runs a case for one place of the high cut's switch.
class Small_ProgramEqHighCut : public ::testing::TestWithParam<std::size_t>
{
};

TEST_P(Small_ProgramEqHighCut, TheFullCutIsThreeDecibelsDownAtTheCornerOfItsCapacitor)
{
    Switches switches;
    switches.high_cut = GetParam();
    // The capacitor sees 1 k beside 10 k, 909.09 Ohm.
    const double corner_hz =
        1.0 / (2.0 * 3.14159265358979323846 * 909.0909 *
               SushiDSP::program_eq::K_HIGH_CUT_FARADS[GetParam()]);

    EXPECT_NEAR(gain_db(switches, with(&Knobs::high_cut, 1.0), corner_hz), -3.01, K_BOUND_DB);
}

INSTANTIATE_TEST_SUITE_P(
    Places, Small_ProgramEqHighCut,
    ::testing::Range<std::size_t>(0, SushiDSP::program_eq::K_HIGH_CUT_HZ.size()), place_name);

TEST(Small_ProgramEqNetwork, AResetForgetsWhatWasPlayed)
{
    Network network;
    ASSERT_TRUE(network.prepare({}, both_low_controls(), K_RATE));
    const double fresh = network.process_sample(1.0);
    network.process_sample(1.0);

    network.reset();

    EXPECT_EQ(network.process_sample(1.0), fresh);
}
