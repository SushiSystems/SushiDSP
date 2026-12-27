/**************************************************************************/
/* test_noise_gate.cpp                                                    */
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
 * @file test_noise_gate.cpp
 * @brief Checks when the gate opens and closes, what it lets through, and that it never allocates.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>
#include <SushiDSP/nodes/noise_gate/noise_gate.hpp>

namespace
{
    constexpr double K_RATE = 48000.0;
    constexpr std::uint32_t K_BLOCK = 256;

    /// @brief One millisecond, in samples.
    constexpr std::size_t K_MS = 48;

    /// @brief Renders a stimulus through a gate at its default panel.
    std::vector<float> gated(const std::vector<float>& stimulus)
    {
        SushiDSP::NoiseGate gate;
        return SushiDSP::measure::render(gate, stimulus, K_RATE, K_BLOCK);
    }

    /// @brief Returns a second of a tone that starts after 100 ms of silence.
    std::vector<float> late_tone(double frequency_hz, float amplitude)
    {
        std::vector<float> signal(100 * K_MS, 0.0f);
        const std::vector<float> tone =
            SushiDSP::measure::sine_stimulus(frequency_hz, K_RATE, 1000 * K_MS, amplitude);
        signal.insert(signal.end(), tone.begin(), tone.end());
        return signal;
    }

    /// @brief Returns white noise of one level, the same on every run.
    std::vector<float> hiss(std::size_t length, float rms)
    {
        std::mt19937 generator(20261226);
        std::normal_distribution<float> normal(0.0f, rms);
        std::vector<float> noise(length);
        std::generate(noise.begin(), noise.end(),
                      [&]
                      {
                          return normal(generator);
                      });
        return noise;
    }

    /// @brief Returns an 82 Hz string of six harmonics over hiss at -70 dBFS: it starts at
    /// -20 dBFS and decays by a tenth of a second or a whole second to a factor of e.
    std::vector<float> plucked_string(double decay_seconds, std::size_t length)
    {
        std::vector<float> signal = hiss(length, 3.16e-4f);
        for (std::size_t n = 0; n < length; ++n)
        {
            const double t = static_cast<double>(n) / K_RATE;
            double sum = 0.0;
            for (int harmonic = 1; harmonic <= 6; ++harmonic)
            {
                sum += std::sin(6.283185307179586 * 82.41 * harmonic * t) / harmonic;
            }
            signal[n] += static_cast<float>(0.05 * sum * std::exp(-t / decay_seconds));
        }
        return signal;
    }

    /// @brief Returns the output over the input where the input is loud enough to divide by.
    /// @return The last such gain before each sample.
    std::vector<float> gains_of(const std::vector<float>& input, const std::vector<float>& output)
    {
        std::vector<float> gains(input.size(), 0.0f);
        float gain = 0.0f;
        for (std::size_t n = 0; n < input.size(); ++n)
        {
            gain = std::fabs(input[n]) > 1.0e-5f ? output[n] / input[n] : gain;
            gains[n] = gain;
        }
        return gains;
    }

    /// @brief Counts how often a gain rises through a half.
    int openings(const std::vector<float>& gains)
    {
        int count = 0;
        for (std::size_t n = 1; n < gains.size(); ++n)
        {
            count += gains[n - 1] < 0.5f && gains[n] >= 0.5f ? 1 : 0;
        }
        return count;
    }

    /// @brief Returns the first sample from a start on whose gain is under a hundredth.
    std::size_t first_closed(const std::vector<float>& gains, std::size_t from)
    {
        const auto place =
            std::find_if(gains.begin() + static_cast<std::ptrdiff_t>(from), gains.end(),
                         [](float gain)
                         {
                             return gain < 0.01f;
                         });
        return static_cast<std::size_t>(place - gains.begin());
    }

    /// @brief Returns the largest magnitude of a signal from a start on.
    float peak_from(const std::vector<float>& signal, std::size_t from)
    {
        float peak = 0.0f;
        for (std::size_t n = from; n < signal.size(); ++n)
        {
            peak = std::max(peak, std::fabs(signal[n]));
        }
        return peak;
    }
} // namespace

TEST(Small_NoiseGate, HissUnderTheThresholdIsHeldDownByTheRange)
{
    const std::vector<float> noise = hiss(500 * K_MS, 3.16e-4f);

    // The default range is 80 dB.
    EXPECT_LT(peak_from(gated(noise), 0), 1.01e-4f * peak_from(noise, 0));
}

TEST(Small_NoiseGate, ANoteIsWholeAMillisecondAfterItStarts)
{
    const std::vector<float> note = late_tone(1000.0, 0.1f);

    const std::vector<float> gains = gains_of(note, gated(note));

    EXPECT_FLOAT_EQ(gains[101 * K_MS], 1.0f);
}

TEST(Small_NoiseGate, AnOpenGatePassesTheNoteUntouched)
{
    const std::vector<float> note = late_tone(1000.0, 0.1f);

    const std::vector<float> output = gated(note);

    EXPECT_TRUE(std::equal(note.begin() + 101 * K_MS, note.end(), output.begin() + 101 * K_MS));
}

TEST(Small_NoiseGate, MainsHumTenDecibelsOverTheThresholdDoesNotOpenTheGate)
{
    const std::vector<float> hum = late_tone(50.0, 0.00562f);

    EXPECT_EQ(openings(gains_of(hum, gated(hum))), 0);
}

TEST(Medium_NoiseGate, ANoteThatRingsOutOpensTheGateOnce)
{
    const std::vector<float> note = plucked_string(1.0, 8000 * K_MS);

    const std::vector<float> gains = gains_of(note, gated(note));

    EXPECT_EQ(openings(gains), 1);
    EXPECT_LT(gains.back(), 0.01f);
}

TEST(Small_NoiseGate, AMutedStringIsSilencedWithinFiftyMilliseconds)
{
    // 16 ms of the detector's window, 10 ms of hold and forty decibels of a quickened release.
    std::vector<float> note = plucked_string(1.0, 400 * K_MS);
    const std::vector<float> noise = hiss(note.size(), 3.16e-4f);
    const std::size_t muted = 200 * K_MS;
    std::copy(noise.begin() + muted, noise.end(), note.begin() + muted);

    const std::vector<float> gains = gains_of(note, gated(note));

    EXPECT_LT(first_closed(gains, muted), muted + 50 * K_MS);
}

TEST(Small_NoiseGate, ALongerReleaseClosesLater)
{
    SushiDSP::NoiseGate quick;
    SushiDSP::NoiseGate slow;
    quick.set_parameter_for_control_thread("release", 50.0f);
    slow.set_parameter_for_control_thread("release", 1000.0f);
    const std::vector<float> note = plucked_string(0.1, 1500 * K_MS);

    const std::vector<float> quick_gains =
        gains_of(note, SushiDSP::measure::render(quick, note, K_RATE, K_BLOCK));
    const std::vector<float> slow_gains =
        gains_of(note, SushiDSP::measure::render(slow, note, K_RATE, K_BLOCK));

    EXPECT_LT(first_closed(quick_gains, 20 * K_MS), first_closed(slow_gains, 20 * K_MS));
}

TEST(Small_NoiseGate, ARangeOfZeroIsAWire)
{
    SushiDSP::NoiseGate gate;
    gate.set_parameter_for_control_thread("range", 0.0f);
    const std::vector<float> noise = hiss(100 * K_MS, 3.16e-4f);

    EXPECT_EQ(SushiDSP::measure::render(gate, noise, K_RATE, K_BLOCK), noise);
}

TEST(Small_NoiseGate, TheGateAddsNoDelay)
{
    SushiDSP::NoiseGate gate;
    gate.prepare({K_RATE, K_BLOCK, 1});

    EXPECT_EQ(gate.latency_samples(), 0u);
}

TEST(Small_NoiseGate, AParameterOutOfItsRangeIsSetToTheRangesEnd)
{
    SushiDSP::NoiseGate gate;

    gate.set_parameter_for_control_thread("threshold", 20.0f);
    gate.set_parameter_for_audio_thread(5, 1.0f);

    EXPECT_EQ(gate.get_parameter("threshold"), -10.0f);
    EXPECT_EQ(gate.get_parameter("release"), 5.0f);
}

TEST(Small_NoiseGate, TheHostsBlockSizeDoesNotChangeTheSound)
{
    const std::vector<float> note = plucked_string(0.1, 500 * K_MS);
    SushiDSP::NoiseGate one;
    SushiDSP::NoiseGate other;

    EXPECT_EQ(SushiDSP::measure::render(one, note, K_RATE, 256),
              SushiDSP::measure::render(other, note, K_RATE, 96));
}

TEST(Small_NoiseGate, ProcessPerformsNoHeapAllocation)
{
    SushiDSP::NoiseGate gate;
    gate.prepare({K_RATE, K_BLOCK, 1});
    const std::vector<float> input = plucked_string(0.1, K_BLOCK);
    std::vector<float> output(K_BLOCK);
    const float* inputs[1] = {input.data()};
    float* outputs[1] = {output.data()};
    SushiDSP::ProcessContext context{outputs, inputs, K_BLOCK, 0.0};

    SushiDSP::test::AllocationTrap trap;
    trap.arm();
    for (int block = 0; block < 60; ++block)
    {
        gate.set_parameter_for_audio_thread(static_cast<std::uint16_t>(block % 6),
                                            static_cast<float>(block));
        gate.process(context);
    }
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
