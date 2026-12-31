/**************************************************************************/
/* test_speaker_excursion.cpp                                             */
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
 * @file test_speaker_excursion.cpp
 * @brief Tests what a moving voice coil adds to the sound.
 * @author Mustafa Garip
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/nodes/cabinet/speaker_excursion.hpp>

#include "tolerance.hpp"

namespace
{
    constexpr double K_RATE = 48000.0;
    constexpr double K_TWO_PI = 6.28318530717958647692;

    /// @brief Holds the third harmonic nobody hears under the first: 80 dB.
    constexpr double K_INAUDIBLE = 1.0e-4;

    /// @brief Returns the motion of a 1x12 with an open back that carries 50 W.
    std::optional<SushiDSP::SpeakerMotion> driven()
    {
        SushiDSP::CabinetBuild build = SushiDSP::build_of(SushiDSP::CabinetLayout::OneByTwelve);
        build.back_opening = 1.0f;
        build.power_watts = 50.0f;
        return SushiDSP::speaker_motion_of(build);
    }

    /// @brief Returns a second of a sine.
    std::vector<float> sine(double level, double hz)
    {
        std::vector<float> samples(48000);
        for (std::size_t i = 0; i < samples.size(); ++i)
        {
            samples[i] = static_cast<float>(
                level * std::sin(K_TWO_PI * hz * static_cast<double>(i) / K_RATE));
        }
        return samples;
    }

    /// @brief Returns the amplitude of a frequency in the second half of a second.
    double amplitude(const std::vector<float>& samples, double hz)
    {
        const std::size_t half = samples.size() / 2;
        double real = 0.0;
        double imaginary = 0.0;
        for (std::size_t i = half; i < samples.size(); ++i)
        {
            const double turn = K_TWO_PI * hz * static_cast<double>(i) / K_RATE;
            real += static_cast<double>(samples[i]) * std::cos(turn);
            imaginary += static_cast<double>(samples[i]) * std::sin(turn);
        }
        return std::hypot(real, imaginary) / (0.5 * static_cast<double>(half));
    }

    /// @brief Returns the third harmonic over the first of a sine a driven speaker plays.
    double third_harmonic(double level, double hz)
    {
        SushiDSP::SpeakerExcursion speaker(K_RATE);
        speaker.publish(driven());
        const std::vector<float> input = sine(level, hz);
        std::vector<float> output(input.size());
        speaker.process(input.data(), output.data(), static_cast<std::uint32_t>(input.size()));
        return amplitude(output, 3.0 * hz) / amplitude(output, hz);
    }
} // namespace

TEST(Small_SpeakerExcursion, WithoutASpeakerTheSoundPassesUnchanged)
{
    SushiDSP::SpeakerExcursion speaker(K_RATE);
    speaker.publish(std::nullopt);
    const std::vector<float> input = sine(1.0, 80.0);
    std::vector<float> output(input.size());

    speaker.process(input.data(), output.data(), static_cast<std::uint32_t>(input.size()));

    EXPECT_EQ(output, input);
}

TEST(Small_SpeakerExcursion, AQuietNoteStaysClean)
{
    EXPECT_LT(third_harmonic(0.01, 80.0), K_INAUDIBLE);
}

TEST(Small_SpeakerExcursion, ALoudLowNoteGainsAThirdHarmonic)
{
    EXPECT_GT(third_harmonic(1.0, 80.0), 0.01);
}

TEST(Small_SpeakerExcursion, ALoudHighNoteGainsLessThanALowOne)
{
    // Excursion falls with the square of the frequency above the resonance.
    EXPECT_LT(third_harmonic(1.0, 1000.0), 0.1 * third_harmonic(1.0, 80.0));
}

TEST(Small_SpeakerExcursion, ResetBringsTheConeToRest)
{
    SushiDSP::SpeakerExcursion speaker(K_RATE);
    speaker.publish(driven());
    const std::vector<float> input = sine(1.0, 80.0);
    std::vector<float> first(1000);
    std::vector<float> second(1000);
    speaker.process(input.data(), first.data(), 1000);

    speaker.reset();
    speaker.process(input.data(), second.data(), 1000);

    EXPECT_EQ(second, first);
}

TEST(Medium_SpeakerExcursion, ProcessPerformsNoHeapAllocation)
{
    SushiDSP::SpeakerExcursion speaker(K_RATE);
    speaker.publish(driven());
    const std::vector<float> input = sine(1.0, 80.0);
    std::vector<float> output(input.size());
    SushiDSP::test::AllocationTrap trap;

    trap.arm();
    speaker.process(input.data(), output.data(), static_cast<std::uint32_t>(input.size()));
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
