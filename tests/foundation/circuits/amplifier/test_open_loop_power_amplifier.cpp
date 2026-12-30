/**************************************************************************/
/* test_open_loop_power_amplifier.cpp                                     */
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
 * @file test_open_loop_power_amplifier.cpp
 * @brief Tests the power amplifier that is modelled without its global feedback.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/circuits/amplifier/open_loop_power_amplifier.hpp>
#include <SushiDSP/foundation/circuits/stages/miller_input_capacitance.hpp>

#include "../sine_gain.hpp"
#include "open_loop_parts.hpp"

namespace
{
    constexpr double K_RATE = 384000.0;

    /// @brief One step of a 24-bit converter at the amplifier's full travel. The stages read
    /// their output from tables, whose rest lies within 1e-7 of their headroom of zero.
    constexpr float K_SILENCE_UNITS = TestSupport::K_OPEN_LOOP_FULL_CLIP_UNITS / 8388608.0f;

    /// @brief Presents a power amplifier's block call one sample at a time.
    struct OneSample
    {
            SushiDSP::OpenLoopPowerAmplifier& amplifier;

            float process_sample(float input)
            {
                amplifier.process(&input, 1);
                return input;
            }
    };

    /// @brief Returns the gain for 10 mV at one frequency.
    double small_signal_gain(const SushiDSP::OpenLoopPowerComponents& parts, double frequency_hz)
    {
        SushiDSP::OpenLoopPowerAmplifier amplifier(K_RATE, parts);
        OneSample stage{amplifier};
        return TestSupport::sine_gain(stage, K_RATE, frequency_hz, 0.02, 0.01);
    }

    /// @brief Returns 20 ms of a square wave of 100 V through an amplifier.
    std::vector<float> overloaded(const SushiDSP::OpenLoopPowerComponents& parts)
    {
        SushiDSP::OpenLoopPowerAmplifier amplifier(K_RATE, parts);
        std::vector<float> block(7680);
        for (std::size_t n = 0; n < block.size(); ++n)
        {
            block[n] = (n / 192) % 2 == 0 ? 100.0f : -100.0f;
        }
        amplifier.process(block.data(), static_cast<std::uint32_t>(block.size()));
        return block;
    }

    /// @brief Returns the loudest sample's magnitude.
    float peak(const std::vector<float>& block)
    {
        const auto [low, high] = std::minmax_element(block.begin(), block.end());
        return std::max(-*low, *high);
    }
} // namespace

TEST(Small_OpenLoopPowerAmplifier, SilenceThroughAMatchedPairStaysSilent)
{
    SushiDSP::OpenLoopPowerAmplifier amplifier(K_RATE, TestSupport::open_loop_parts());
    std::vector<float> block(256, 0.0f);

    amplifier.process(block.data(), 256);

    EXPECT_LT(peak(block), K_SILENCE_UNITS);
}

TEST(Medium_OpenLoopPowerAmplifier, AnOverloadedOutputStaysNearTheTubesFullTravel)
{
    // A square through the transformer's high-pass overshoots by its tilt, under a half here.
    const float loudest = peak(overloaded(TestSupport::open_loop_parts()));

    EXPECT_GT(loudest, 0.5f * TestSupport::K_OPEN_LOOP_FULL_CLIP_UNITS);
    EXPECT_LT(loudest, 1.5f * TestSupport::K_OPEN_LOOP_FULL_CLIP_UNITS);
}

TEST(Medium_OpenLoopPowerAmplifier, ThePoleOfTheInvertersGridCostsThreeDecibelsAtItsCorner)
{
    // 1 MOhm puts the corner where the transformer passes everything.
    SushiDSP::OpenLoopPowerComponents with_pole = TestSupport::open_loop_parts();
    with_pole.inverter_source_ohms = 1.0e6;
    const SushiDSP::DrawnTriode& triode = with_pole.inverter.triode;
    const double corner =
        SushiDSP::miller_capacitance_of(triode.circuit.tube).corner_hz(triode.gain, 1.0e6);
    const double frequency = K_RATE / std::round(K_RATE / corner);

    const double measured = small_signal_gain(with_pole, frequency) /
                            small_signal_gain(TestSupport::open_loop_parts(), frequency);

    EXPECT_NEAR(measured, 1.0 / std::hypot(1.0, frequency / corner), 0.01);
}

TEST(Medium_OpenLoopPowerAmplifier, ASaggingSupplyLowersALoudOutput)
{
    SushiDSP::OpenLoopPowerComponents sagging = TestSupport::open_loop_parts();
    sagging.supply = {0.3f, 0.005f, 1.0f};
    const std::vector<float> stiff_block = overloaded(TestSupport::open_loop_parts());
    const std::vector<float> sagging_block = overloaded(sagging);

    EXPECT_LT(std::fabs(sagging_block.back()), 0.95f * std::fabs(stiff_block.back()));
}

TEST(Medium_OpenLoopPowerAmplifier, AMismatchedPairLeansTheOutput)
{
    // A matched pair answers both halves of a wave alike, so its second harmonic is nothing.
    SushiDSP::OpenLoopPowerComponents mismatched = TestSupport::open_loop_parts();
    mismatched.grid_bias_mismatch_volts = 2.0f;
    SushiDSP::OpenLoopPowerAmplifier matched_pair(K_RATE, TestSupport::open_loop_parts());
    SushiDSP::OpenLoopPowerAmplifier leaning_pair(K_RATE, mismatched);
    float matched_sample = 0.0f;
    float leaning_sample = 0.0f;

    matched_pair.process(&matched_sample, 1);
    leaning_pair.process(&leaning_sample, 1);

    EXPECT_LT(std::fabs(matched_sample), K_SILENCE_UNITS);
    EXPECT_GT(std::fabs(leaning_sample), K_SILENCE_UNITS);
}
