/**************************************************************************/
/* test_tone.cpp                                                          */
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
 * @file test_tone.cpp
 * @brief Implements the test tone a response is measured with.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/deconvolution/test_tone.hpp>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <utility>

#include <SushiDSP/foundation/math/exponential_sweep.hpp>

#include "marker.hpp"
#include "sample_count.hpp"

namespace SushiDSP
{
    namespace
    {
        constexpr double K_PI = 3.14159265358979323846;
        constexpr double K_GAP_SECONDS = 0.5;
        constexpr double K_FADE_IN_SECONDS = 0.1;
        constexpr double K_MARKER_LIKENESS = 0.99;

        /// @brief Counts as silence below this share of the peak.
        constexpr float K_SILENCE = 1e-3f;

        /// @brief Ends a sweep on its last zero crossing, so it stops without a step.
        void cut_at_last_crossing(std::vector<float>& sweep)
        {
            std::size_t end = sweep.size();
            while (end > 1 && std::signbit(sweep[end - 1]) == std::signbit(sweep[end - 2]))
            {
                --end;
            }
            sweep.resize(end - 1);
        }

        void fade_in(std::vector<float>& samples, std::size_t length)
        {
            for (std::size_t n = 0; n < std::min(length, samples.size()); ++n)
            {
                const double phase = K_PI * static_cast<double>(n) / static_cast<double>(length);
                samples[n] *= static_cast<float>(0.5 - 0.5 * std::cos(phase));
            }
        }

        float peak_of(const std::vector<float>& samples)
        {
            float peak = 0.0f;
            for (const float sample : samples)
            {
                peak = std::max(peak, std::abs(sample));
            }
            return peak;
        }

        /// @brief Returns the place behind the last sound of a stretch, or its begin when silent.
        std::size_t sound_end(const std::vector<float>& samples, std::size_t begin, std::size_t end,
                              float threshold)
        {
            while (end > begin && std::abs(samples[end - 1]) <= threshold)
            {
                --end;
            }
            return end;
        }
    } // namespace

    TestTone make_test_tone(const SweepDesign& design)
    {
        assert(design.sample_rate >= 32000.0 && "the marker needs a rate of 32 kHz or more");
        assert(design.seconds >= 0.2 && design.tail_seconds >= 0.0 && "the sweep is too short");
        const double rate = design.sample_rate;
        const auto level = static_cast<float>(std::pow(10.0, design.level_dbfs / 20.0));
        std::vector<float> sweep =
            exponential_sweep(rate, design.start_hz, rate / 2.0, design.seconds, level);
        cut_at_last_crossing(sweep);
        fade_in(sweep, samples_in(K_FADE_IN_SECONDS, rate));
        const std::vector<float> marker = make_marker(rate);
        const std::size_t gap = samples_in(K_GAP_SECONDS, rate);

        TestTone tone;
        tone.sample_rate = rate;
        tone.has_markers = true;
        tone.first_marker = gap;
        tone.sweep_begin = tone.first_marker + marker.size() + gap;
        tone.sweep_length = sweep.size();
        tone.tail_length = samples_in(design.tail_seconds, rate);
        tone.last_marker = tone.sweep_begin + tone.sweep_length + tone.tail_length;
        tone.samples.assign(tone.last_marker + marker.size() + gap, 0.0f);
        std::copy(sweep.begin(), sweep.end(),
                  tone.samples.begin() + static_cast<std::ptrdiff_t>(tone.sweep_begin));
        for (std::size_t n = 0; n < marker.size(); ++n)
        {
            tone.samples[tone.first_marker + n] = level * marker[n];
            tone.samples[tone.last_marker + n] = level * marker[n];
        }
        return tone;
    }

    TestTone read_test_tone(std::vector<float> samples, double sample_rate)
    {
        TestTone tone;
        tone.samples = std::move(samples);
        tone.sample_rate = sample_rate;
        const float threshold = K_SILENCE * peak_of(tone.samples);

        const std::vector<float> marker = make_marker(sample_rate);
        const std::size_t gap = samples_in(K_GAP_SECONDS, sample_rate);
        const std::size_t sweep_begin = 2 * gap + marker.size();
        if (tone.samples.size() > sweep_begin + marker.size() + gap)
        {
            const std::size_t last_marker = tone.samples.size() - gap - marker.size();
            const std::size_t end = sound_end(tone.samples, sweep_begin, last_marker, threshold);
            if (end > sweep_begin && likeness(tone.samples, marker, gap) > K_MARKER_LIKENESS &&
                likeness(tone.samples, marker, last_marker) > K_MARKER_LIKENESS)
            {
                tone.has_markers = true;
                tone.first_marker = gap;
                tone.last_marker = last_marker;
                tone.sweep_begin = sweep_begin;
                tone.sweep_length = end - sweep_begin;
                tone.tail_length = last_marker - end;
                return tone;
            }
        }

        const std::size_t end = sound_end(tone.samples, 0, tone.samples.size(), threshold);
        while (tone.sweep_begin < end && std::abs(tone.samples[tone.sweep_begin]) <= threshold)
        {
            ++tone.sweep_begin;
        }
        tone.sweep_length = end - tone.sweep_begin;
        tone.tail_length = tone.samples.size() - end;
        return tone;
    }
} // namespace SushiDSP
