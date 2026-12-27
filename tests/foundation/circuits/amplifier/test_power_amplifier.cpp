/**************************************************************************/
/* test_power_amplifier.cpp                                               */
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
 * @file test_power_amplifier.cpp
 * @brief Tests the power amplifier from its inverter to its transformer.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/circuits/amplifier/power_amplifier.hpp>

#include "../sine_gain.hpp"
#include "power_parts.hpp"

namespace
{
    constexpr double K_RATE = 384000.0;

    /// @brief Presents a power amplifier's block call one sample at a time.
    struct OneSample
    {
            SushiDSP::PowerAmplifier& amplifier;

            float process_sample(float input)
            {
                amplifier.process(&input, 1);
                return input;
            }
    };

    /// @brief Returns the gain for 10 mV at 1 kHz under one setting of the panel.
    double small_signal_gain(const SushiDSP::PowerAmplifierSettings& settings)
    {
        SushiDSP::PowerAmplifier amplifier(K_RATE, TestSupport::power_parts(2));
        amplifier.apply(settings);
        OneSample stage{amplifier};
        return TestSupport::sine_gain(stage, K_RATE, 1000.0, 0.02, 0.01);
    }

    /// @brief Returns settings with a feedback divider of 1 in 11.
    SushiDSP::PowerAmplifierSettings settings_with(bool closed)
    {
        SushiDSP::PowerAmplifierSettings settings;
        settings.feedback = {SushiDSP::FirstOrderImpedance::resistor(47000.0),
                             SushiDSP::FirstOrderImpedance::resistor(4700.0)};
        settings.feedback_closed = closed;
        return settings;
    }

    /// @brief Returns the loudest sample of 20 ms of a square wave of 100 V.
    float overloaded_peak()
    {
        SushiDSP::PowerAmplifier amplifier(K_RATE, TestSupport::power_parts(2));
        amplifier.apply(settings_with(false));
        std::vector<float> block(7680);
        for (std::size_t n = 0; n < block.size(); ++n)
        {
            block[n] = (n / 192) % 2 == 0 ? 100.0f : -100.0f;
        }
        amplifier.process(block.data(), static_cast<std::uint32_t>(block.size()));
        return std::fabs(*std::max_element(block.begin(), block.end(),
                                           [](float a, float b)
                                           {
                                               return std::fabs(a) < std::fabs(b);
                                           }));
    }
} // namespace

TEST(Small_PowerAmplifier, SilenceStaysSilent)
{
    SushiDSP::PowerAmplifier amplifier(K_RATE, TestSupport::power_parts(2));
    std::vector<float> block(256, 0.0f);

    amplifier.process(block.data(), 256);

    EXPECT_LT(std::fabs(block.back()), 1.0e-3f);
}

TEST(Medium_PowerAmplifier, ClosingTheFeedbackDividesTheGainByOnePlusTheLoopGain)
{
    // 20 times the divider's 1 in 11, on a speaker of one impedance.
    EXPECT_NEAR(small_signal_gain(settings_with(false)) / small_signal_gain(settings_with(true)),
                1.0 + TestSupport::K_POWER_FORWARD_GAIN / 11.0, 0.02);
}

TEST(Medium_PowerAmplifier, OnePairOfTwoGivesHalfTheOutput)
{
    SushiDSP::PowerAmplifierSettings one_pair = settings_with(false);
    one_pair.halves = 0b0011u;

    EXPECT_NEAR(small_signal_gain(one_pair) / small_signal_gain(settings_with(false)), 0.5, 0.005);
}

TEST(Medium_PowerAmplifier, ALowerSupplyScalesTheOutput)
{
    SushiDSP::PowerAmplifierSettings lowered = settings_with(false);
    lowered.supply = 1;

    EXPECT_NEAR(small_signal_gain(lowered) / small_signal_gain(settings_with(false)), 0.5, 0.005);
}

TEST(Medium_PowerAmplifier, AnOverloadedOutputStaysNearTheTubesFullTravel)
{
    // A square through the transformer's high-pass overshoots by its tilt, under a half here.
    const float peak = overloaded_peak();

    EXPECT_GT(peak, 0.5f * SushiDSP::PowerAmplifier::K_FULL_CLIP_UNITS);
    EXPECT_LT(peak, 1.5f * SushiDSP::PowerAmplifier::K_FULL_CLIP_UNITS);
}
