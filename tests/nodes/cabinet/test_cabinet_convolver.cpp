/**************************************************************************/
/* test_cabinet_convolver.cpp                                             */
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
 * @file test_cabinet_convolver.cpp
 * @brief Tests CabinetConvolver against the direct form and across a change of response.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_convolver.hpp>

#include "foundation/math/fft_error_bound.hpp"
#include "tolerance.hpp"

namespace
{
    constexpr double K_SAMPLE_RATE = 48000.0;
    constexpr std::uint32_t K_PARTITION = 128;
    constexpr std::size_t K_SIGNAL = 5000;
    constexpr float K_STEP = 0.05f;

    /// @brief Returns the first x.size() samples of the convolution of x and h.
    std::vector<double> direct_convolution(const std::vector<float>& x, const std::vector<float>& h)
    {
        std::vector<double> y(x.size(), 0.0);
        for (std::size_t n = 0; n < x.size(); ++n)
        {
            for (std::size_t k = 0; k < h.size() && k <= n; ++k)
            {
                y[n] += static_cast<double>(x[n - k]) * h[k];
            }
        }
        return y;
    }

    /// @brief Returns a decaying sine of 300 samples.
    std::vector<float> decaying_response(float step)
    {
        std::vector<float> response(300);
        for (std::size_t i = 0; i < response.size(); ++i)
        {
            const float n = static_cast<float>(i);
            response[i] = std::sin(step * n) * std::exp(-0.01f * n);
        }
        return response;
    }

    /// @brief Returns a sine of amplitude one.
    std::vector<float> sine()
    {
        std::vector<float> signal(K_SIGNAL);
        for (std::size_t i = 0; i < signal.size(); ++i)
        {
            signal[i] = std::sin(K_STEP * static_cast<float>(i));
        }
        return signal;
    }

    /// @brief Plays a part of a signal in blocks whose lengths repeat, onto the end of an output.
    void play(SushiDSP::CabinetConvolver& convolver, const std::vector<float>& signal,
              std::size_t end, const std::vector<std::uint32_t>& blocks, std::vector<float>& output)
    {
        std::size_t next = 0;
        while (output.size() < end)
        {
            const std::size_t begin = output.size();
            const auto frames = static_cast<std::uint32_t>(
                std::min<std::size_t>(blocks[next++ % blocks.size()], end - begin));
            output.resize(begin + frames);
            convolver.process(signal.data() + begin, output.data() + begin, frames);
        }
    }

    /// @brief Plays the sine through one response, and from the middle on through another.
    std::vector<float> play_with_swap(const std::vector<float>& before,
                                      const std::vector<float>& after)
    {
        const std::vector<float> signal = sine();
        SushiDSP::CabinetConvolver convolver(K_SAMPLE_RATE);
        std::vector<float> output;
        convolver.publish(before);
        play(convolver, signal, K_SIGNAL / 2, {100}, output);
        convolver.publish(after);
        play(convolver, signal, K_SIGNAL, {100}, output);
        return output;
    }

    /// @brief Returns the largest difference between neighbouring samples.
    double largest_step(const std::vector<float>& samples)
    {
        double largest = 0.0;
        for (std::size_t i = 1; i < samples.size(); ++i)
        {
            largest = std::max(largest, std::abs(static_cast<double>(samples[i]) - samples[i - 1]));
        }
        return largest;
    }
} // namespace

TEST(Small_CabinetConvolver, MatchesTheDirectFormForIrregularBlocks)
{
    const std::vector<float> response = decaying_response(0.37f);
    const std::vector<float> signal = sine();
    SushiDSP::CabinetConvolver convolver(K_SAMPLE_RATE);
    convolver.publish(response);

    std::vector<float> output;
    play(convolver, signal, K_SIGNAL, {1, 7, 64, 100, 256, 1000, 4096}, output);

    const std::vector<double> expected = direct_convolution(signal, response);
    double worst = 0.0;
    for (std::size_t n = K_PARTITION; n < output.size(); ++n)
    {
        worst = std::max(worst, std::abs(output[n] - expected[n - K_PARTITION]));
    }
    const double window_norm =
        std::sqrt(2.0) * TestSupport::largest_block_norm(signal, K_PARTITION);
    const double bound = TestSupport::partitioned_block_error_bound(
        K_PARTITION, 3, window_norm, TestSupport::largest_slice_l1(response, K_PARTITION));
    EXPECT_TRUE(TestSupport::is_within(TestSupport::measure_error(worst, 0.0, bound)));
}

TEST(Small_CabinetConvolver, LatencyIsOnePartition)
{
    EXPECT_EQ(SushiDSP::CabinetConvolver(K_SAMPLE_RATE).latency_samples(), K_PARTITION);
}

TEST(Small_CabinetConvolver, SwappingToTheSameResponseChangesNoSample)
{
    const std::vector<float> response = decaying_response(0.37f);
    SushiDSP::CabinetConvolver steady(K_SAMPLE_RATE);
    steady.publish(response);
    std::vector<float> expected;
    play(steady, sine(), K_SIGNAL, {100}, expected);

    EXPECT_EQ(play_with_swap(response, response), expected);
}

TEST(Small_CabinetConvolver, ANewResponseSoundsAsIfItHadAlwaysPlayed)
{
    const std::vector<float> after = decaying_response(0.9f);
    SushiDSP::CabinetConvolver steady(K_SAMPLE_RATE);
    steady.publish(after);
    std::vector<float> expected;
    play(steady, sine(), K_SIGNAL, {100}, expected);

    const std::vector<float> swapped = play_with_swap(decaying_response(0.37f), after);

    // The fade ends two partitions after the change at the latest.
    const auto settled = static_cast<std::ptrdiff_t>(K_SIGNAL / 2 + 3 * K_PARTITION);
    EXPECT_TRUE(std::equal(swapped.begin() + settled, swapped.end(), expected.begin() + settled));
}

TEST(Small_CabinetConvolver, SwappingFadesOverOnePartition)
{
    const std::vector<float> output = play_with_swap({1.0f}, {0.5f});

    // The sine moves by its angular step at the most, and the fade by half over a partition.
    const double fade = 0.5 / K_PARTITION;
    EXPECT_LE(largest_step(output), static_cast<double>(K_STEP) + fade + 1e-5);
}

TEST(Small_CabinetConvolver, SwappingPerformsNoHeapAllocationOnTheAudioThread)
{
    const std::vector<float> signal = sine();
    SushiDSP::CabinetConvolver convolver(K_SAMPLE_RATE);
    convolver.publish(decaying_response(0.37f));
    std::vector<float> output(K_SIGNAL, 0.0f);
    convolver.process(signal.data(), output.data(), 300);
    convolver.publish(decaying_response(0.9f));
    SushiDSP::test::AllocationTrap trap;

    trap.arm();
    convolver.process(signal.data(), output.data(), 300);
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}

TEST(Small_CabinetConvolver, ResetForgetsThePastInput)
{
    const std::vector<float> signal = sine();
    const std::vector<float> silence(300, 0.0f);
    SushiDSP::CabinetConvolver convolver(K_SAMPLE_RATE);
    convolver.publish(decaying_response(0.37f));
    std::vector<float> output(300, 1.0f);
    convolver.process(signal.data(), output.data(), 300);

    convolver.reset();
    convolver.process(silence.data(), output.data(), 300);

    EXPECT_EQ(output, silence);
}
