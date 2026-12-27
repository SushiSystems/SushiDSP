/**************************************************************************/
/* test_pitch_shifter.cpp                                                 */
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
 * @file test_pitch_shifter.cpp
 * @brief Checks the pitch, the purity and the delay of the shifted note.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>
#include <SushiDSP/nodes/pitch_shifter/pitch_shifter.hpp>

namespace
{
    constexpr double K_RATE = 48000.0;
    constexpr double K_TWO_PI = 6.283185307179586;
    constexpr std::uint32_t K_BLOCK = 256;

    /// @brief One millisecond, in samples.
    constexpr std::size_t K_MS = 48;

    /// @brief The interval control's index for the unison.
    constexpr int K_UNISON = 12;

    /// @brief Renders a stimulus at one interval.
    std::vector<float> shifted(const std::vector<float>& stimulus, int semitones,
                               float cents = 0.0f)
    {
        SushiDSP::PitchShifter shifter;
        shifter.set_parameter_for_control_thread("interval",
                                                 static_cast<float>(K_UNISON + semitones));
        shifter.set_parameter_for_control_thread("fine", cents);
        return SushiDSP::measure::render(shifter, stimulus, K_RATE, K_BLOCK);
    }

    /// @brief The best fit of one sine to the end of a signal.
    struct SineFit
    {
            double amplitude; ///< The sine's peak.
            double residual;  ///< The rest's power over the signal's, as an amplitude ratio.
    };

    /// @brief Fits a sine of a known frequency to the last half second of a signal.
    SineFit fit_sine(const std::vector<float>& signal, double frequency_hz)
    {
        const std::size_t length = 500 * K_MS;
        const float* const tail = signal.data() + signal.size() - length;
        double in_phase = 0.0;
        double quadrature = 0.0;
        double power = 0.0;
        for (std::size_t n = 0; n < length; ++n)
        {
            const double angle = K_TWO_PI * frequency_hz * static_cast<double>(n) / K_RATE;
            in_phase += tail[n] * std::sin(angle);
            quadrature += tail[n] * std::cos(angle);
            power += static_cast<double>(tail[n]) * tail[n];
        }
        const double scale = 2.0 / static_cast<double>(length);
        const double amplitude = scale * std::hypot(in_phase, quadrature);
        const double fitted = 0.5 * amplitude * amplitude * static_cast<double>(length);
        return {amplitude, std::sqrt(std::max(power - fitted, 0.0) / power)};
    }

    /// @brief Returns a second and a half of an E major chord, one sine for each of three strings.
    std::vector<float> chord()
    {
        std::vector<float> sum = SushiDSP::measure::sine_stimulus(82.41, K_RATE, 1500 * K_MS, 0.1f);
        for (const double frequency : {123.47, 207.65})
        {
            const std::vector<float> string =
                SushiDSP::measure::sine_stimulus(frequency, K_RATE, sum.size(), 0.1f);
            std::transform(sum.begin(), sum.end(), string.begin(), sum.begin(),
                           [](float a, float b)
                           {
                               return a + b;
                           });
        }
        return sum;
    }

    /// @brief Returns how many milliseconds after a pick the output answers it, over a string
    /// that has already been ringing for @p before milliseconds.
    double attack_delay_ms(int semitones, std::size_t before)
    {
        std::vector<float> signal =
            SushiDSP::measure::sine_stimulus(110.0, K_RATE, (before + 100) * K_MS, 0.1f);
        const std::vector<float> pick =
            SushiDSP::measure::sine_stimulus(4500.0, K_RATE, 20 * K_MS, 0.5f);
        std::transform(pick.begin(), pick.end(), signal.begin() + before * K_MS,
                       signal.begin() + before * K_MS,
                       [](float a, float b)
                       {
                           return a + b;
                       });

        const std::vector<float> output = shifted(signal, semitones);
        const auto from = output.begin() + before * K_MS;
        const auto heard = std::find_if(from, output.end(),
                                        [](float sample)
                                        {
                                            return std::fabs(sample) > 0.25f;
                                        });
        return static_cast<double>(heard - from) / K_MS;
    }

    /// @brief Returns noise at full scale, the same on every run.
    std::vector<float> full_scale_noise(std::size_t length)
    {
        std::mt19937 generator(20261226);
        std::uniform_real_distribution<float> uniform(-1.0f, 1.0f);
        std::vector<float> noise(length);
        std::generate(noise.begin(), noise.end(),
                      [&]
                      {
                          return uniform(generator);
                      });
        return noise;
    }

    /// @brief Holds the interval each case tests.
    class Medium_PitchShifterInterval : public ::testing::TestWithParam<int>
    {
    };
} // namespace

TEST_P(Medium_PitchShifterInterval, ANoteComesOutAtItsTemperedPitchWithItsLevel)
{
    // Half a second of a tone a cent off its frequency leaves a residual of a fifth.
    const double target = 220.0 * std::exp2(GetParam() / 12.0);

    const SineFit fit = fit_sine(
        shifted(SushiDSP::measure::sine_stimulus(220.0, K_RATE, 1500 * K_MS, 0.25f), GetParam()),
        target);

    EXPECT_NEAR(20.0 * std::log10(fit.amplitude / 0.25), 0.0, 0.5);
    EXPECT_LT(fit.residual, 0.1);
}

TEST_P(Medium_PitchShifterInterval, FullScaleNoiseStaysFinite)
{
    const std::vector<float> output =
        shifted(full_scale_noise(1000 * K_MS), GetParam(), GetParam() < 0 ? -50.0f : 50.0f);

    EXPECT_TRUE(std::all_of(output.begin(), output.end(),
                            [](float sample)
                            {
                                return std::isfinite(sample);
                            }));
}

INSTANTIATE_TEST_SUITE_P(Intervals, Medium_PitchShifterInterval,
                         ::testing::Values(-12, -7, -5, -2, -1, 1, 3, 7, 12),
                         [](const ::testing::TestParamInfo<int>& info)
                         {
                             return (info.param < 0 ? "Down" : "Up") +
                                    std::to_string(std::abs(info.param));
                         });

TEST(Medium_PitchShifter, EveryStringOfAChordMovesByTheSameInterval)
{
    const double ratio = std::exp2(-2.0 / 12.0);

    const std::vector<float> output = shifted(chord(), -2);

    for (const double string : {82.41, 123.47, 207.65})
    {
        EXPECT_NEAR(20.0 * std::log10(fit_sine(output, string * ratio).amplitude / 0.1), 0.0, 1.5)
            << string;
    }
}

TEST(Medium_PitchShifter, FineMovesTheNoteByCents)
{
    const std::vector<float> note =
        SushiDSP::measure::sine_stimulus(220.0, K_RATE, 1500 * K_MS, 0.25f);

    EXPECT_LT(fit_sine(shifted(note, 0, 30.0f), 220.0 * std::exp2(30.0 / 1200.0)).residual, 0.1);
}

TEST(Medium_PitchShifter, ALoweredPickIsHeardWithinThreeMilliseconds)
{
    // The string has rung long enough for the reader to have fallen far behind it.
    EXPECT_LT(attack_delay_ms(-2, 900), 3.0);
    EXPECT_LT(attack_delay_ms(-5, 900), 3.0);
}

TEST(Medium_PitchShifter, ARaisedPickIsHeardWithinTenMilliseconds)
{
    EXPECT_LT(attack_delay_ms(5, 900), 10.0);
    EXPECT_LT(attack_delay_ms(12, 900), 10.0);
}

TEST(Small_PitchShifter, TheUnisonIsTheInputAfterTheReportedDelay)
{
    const std::vector<float> note = SushiDSP::measure::sine_stimulus(220.0, K_RATE, 4800, 0.25f);
    SushiDSP::PitchShifter shifter;
    shifter.set_parameter_for_control_thread("interval", static_cast<float>(K_UNISON));

    const std::vector<float> output = SushiDSP::measure::render(shifter, note, K_RATE, K_BLOCK);

    const std::size_t delay = shifter.latency_samples();
    EXPECT_NEAR(output[2400 + delay], note[2400], 1.0e-6);
    EXPECT_NEAR(output[4000 + delay], note[4000], 1.0e-6);
}

TEST(Small_PitchShifter, AMixOfZeroIsTheDrySignalAfterTheReportedDelay)
{
    const std::vector<float> note = SushiDSP::measure::sine_stimulus(220.0, K_RATE, 4800, 0.25f);
    SushiDSP::PitchShifter shifter;
    shifter.set_parameter_for_control_thread("mix", 0.0f);

    const std::vector<float> output = SushiDSP::measure::render(shifter, note, K_RATE, K_BLOCK);

    EXPECT_EQ(output[4000 + shifter.latency_samples()], note[4000]);
}

TEST(Small_PitchShifter, SilenceStaysSilent)
{
    const std::vector<float> silence(100 * K_MS, 0.0f);

    EXPECT_EQ(shifted(silence, -2), silence);
    EXPECT_EQ(shifted(silence, 7), silence);
}

TEST(Medium_PitchShifter, TheHostsBlockSizeDoesNotChangeTheSound)
{
    const std::vector<float> note = chord();
    SushiDSP::PitchShifter one;
    SushiDSP::PitchShifter other;

    EXPECT_EQ(SushiDSP::measure::render(one, note, K_RATE, 256),
              SushiDSP::measure::render(other, note, K_RATE, 96));
}

TEST(Medium_PitchShifter, ResetGivesTheFirstRenderAgain)
{
    SushiDSP::PitchShifter shifter;
    const std::vector<float> note = chord();
    const std::vector<float> first = SushiDSP::measure::render(shifter, note, K_RATE, K_BLOCK);

    shifter.reset();

    std::vector<float> again(K_BLOCK);
    const float* inputs[1] = {note.data()};
    float* outputs[1] = {again.data()};
    SushiDSP::ProcessContext context{outputs, inputs, K_BLOCK, 0.0};
    shifter.process(context);
    EXPECT_TRUE(std::equal(again.begin(), again.end(), first.begin()));
}

TEST(Medium_PitchShifter, ProcessPerformsNoHeapAllocation)
{
    SushiDSP::PitchShifter shifter;
    shifter.prepare({K_RATE, K_BLOCK, 1});
    const std::vector<float> input = full_scale_noise(K_BLOCK);
    std::vector<float> output(K_BLOCK);
    const float* inputs[1] = {input.data()};
    float* outputs[1] = {output.data()};
    SushiDSP::ProcessContext context{outputs, inputs, K_BLOCK, 0.0};

    SushiDSP::test::AllocationTrap trap;
    trap.arm();
    for (int block = 0; block < 250; ++block)
    {
        shifter.set_parameter_for_audio_thread(0, static_cast<float>(block / 10));
        shifter.process(context);
    }
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
