/**************************************************************************/
/* pitch_tracker.cpp                                                      */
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
 * @file pitch_tracker.cpp
 * @brief Implements the tuner's input tap, its pitch search and its note names.
 * @author Mustafa Garip & Sushi Systems
 */

#include "pitch_tracker.hpp"

#include <algorithm>
#include <cmath>

namespace
{
    /// @brief Holds the lowest pitch the tuner reports, in hertz.
    constexpr double K_LOWEST_HZ = 40.0;

    /// @brief Holds the highest pitch the tuner reports, in hertz.
    constexpr double K_HIGHEST_HZ = 1300.0;

    /// @brief Holds the rate the coarse search runs at, in hertz.
    constexpr double K_SEARCH_HZ = 12000.0;

    /// @brief Holds the normalized difference under which a lag counts as a period.
    constexpr double K_THRESHOLD = 0.15;

    /// @brief Holds the level under which the input counts as silence, as a mean square.
    constexpr double K_SILENCE = 1.0e-7;

    /// @brief Averages groups of samples, which lowers the rate by the group's size.
    std::vector<float> decimate(const std::vector<float>& samples, std::size_t factor)
    {
        std::vector<float> result(samples.size() / factor, 0.0f);
        for (std::size_t index = 0; index < result.size(); ++index)
        {
            float sum = 0.0f;
            for (std::size_t within = 0; within < factor; ++within)
            {
                sum += samples[index * factor + within];
            }
            result[index] = sum / static_cast<float>(factor);
        }
        return result;
    }

    /// @brief Sums the squared difference between a signal and itself moved by a lag.
    /// @pre window + lag is not above samples.size().
    double difference(const std::vector<float>& samples, std::size_t window, std::size_t lag)
    {
        double sum = 0.0;
        for (std::size_t index = 0; index < window; ++index)
        {
            const double step = static_cast<double>(samples[index]) -
                                static_cast<double>(samples[index + lag]);
            sum += step * step;
        }
        return sum;
    }

    /// @brief Finds the first lag whose cumulative mean normalized difference falls under the
    /// threshold and stops falling (de Cheveigne and Kawahara, 2002, steps 3 and 4).
    std::optional<std::size_t> first_period(const std::vector<float>& samples,
                                            std::size_t shortest, std::size_t longest)
    {
        const std::size_t window = samples.size() - longest - 1;
        double running = 0.0;
        double previous = 1.0;
        bool below = false;
        for (std::size_t lag = 1; lag <= longest; ++lag)
        {
            const double value = difference(samples, window, lag);
            running += value;
            const double normalized =
                running > 0.0 ? value * static_cast<double>(lag) / running : 1.0;
            if (below && normalized > previous)
            {
                return lag - 1;
            }
            below = lag >= shortest && normalized < K_THRESHOLD;
            previous = normalized;
        }
        return std::nullopt;
    }

    /// @brief Finds the period near a coarse lag at the full rate, between the samples.
    double refine(const std::vector<float>& samples, std::size_t coarse, std::size_t reach)
    {
        const std::size_t from = coarse > reach + 1 ? coarse - reach : 2;
        const std::size_t to = coarse + reach;
        const std::size_t window = samples.size() - to - 2;
        std::size_t best = from;
        double lowest = difference(samples, window, from);
        for (std::size_t lag = from + 1; lag <= to; ++lag)
        {
            const double value = difference(samples, window, lag);
            if (value < lowest)
            {
                lowest = value;
                best = lag;
            }
        }
        const double before = difference(samples, window, best - 1);
        const double after = difference(samples, window, best + 1);
        const double curve = before - 2.0 * lowest + after;
        const double shift = curve > 0.0 ? 0.5 * (before - after) / curve : 0.0;
        return static_cast<double>(best) + std::clamp(shift, -0.5, 0.5);
    }
} // namespace

void InputTap::write(const float* samples, std::uint32_t count) noexcept
{
    const std::uint64_t start = written_.load(std::memory_order_relaxed);
    for (std::uint32_t index = 0; index < count; ++index)
    {
        ring_[(start + index) % K_LENGTH].store(samples[index], std::memory_order_relaxed);
    }
    written_.store(start + count, std::memory_order_release);
}

void InputTap::latest(std::vector<float>& samples_out) const
{
    samples_out.resize(K_WINDOW);
    const std::uint64_t end = written_.load(std::memory_order_acquire);
    for (std::size_t index = 0; index < K_WINDOW; ++index)
    {
        const std::uint64_t at = end + K_LENGTH - K_WINDOW + index;
        samples_out[index] = ring_[at % K_LENGTH].load(std::memory_order_relaxed);
    }
}

std::optional<double> detect_pitch(const std::vector<float>& samples, double sample_rate)
{
    double energy = 0.0;
    for (const float sample : samples)
    {
        energy += static_cast<double>(sample) * static_cast<double>(sample);
    }
    if (samples.empty() || energy < K_SILENCE * static_cast<double>(samples.size()))
    {
        return std::nullopt;
    }
    const std::size_t factor =
        std::max<std::size_t>(1, static_cast<std::size_t>(sample_rate / K_SEARCH_HZ));
    const std::vector<float> coarse = decimate(samples, factor);
    const double rate = sample_rate / static_cast<double>(factor);
    // A period past half the window leaves too little signal to compare.
    const std::size_t longest = std::min(static_cast<std::size_t>(std::ceil(rate / K_LOWEST_HZ)),
                                         coarse.size() / 2);
    const std::size_t shortest = static_cast<std::size_t>(rate / K_HIGHEST_HZ);
    const std::optional<std::size_t> period = first_period(coarse, shortest, longest);
    if (!period.has_value())
    {
        return std::nullopt;
    }
    return sample_rate / refine(samples, *period * factor, factor + 1);
}

Note nearest_note(double frequency_hz)
{
    static constexpr const char* K_NAMES[] = {"C",  "C#", "D",  "D#", "E",  "F",
                                              "F#", "G",  "G#", "A",  "A#", "B"};
    const double number = 69.0 + 12.0 * std::log2(frequency_hz / 440.0);
    const int nearest = static_cast<int>(std::lround(number));
    Note note;
    note.name = K_NAMES[((nearest % 12) + 12) % 12];
    note.octave = static_cast<int>(std::floor(static_cast<double>(nearest) / 12.0)) - 1;
    note.cents = 100.0 * (number - static_cast<double>(nearest));
    return note;
}
