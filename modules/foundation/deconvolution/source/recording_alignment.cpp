/**************************************************************************/
/* recording_alignment.cpp                                                */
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
 * @file recording_alignment.cpp
 * @brief Implements the inspection of a recorded test tone and the removal of its drift.
 * @author Mustafa Garip
 * @see docs/design/SUSHIDSP/DECONVOLVER.md
 */

#include <SushiDSP/foundation/deconvolution/recording_alignment.hpp>

#include <algorithm>
#include <cmath>

#include <SushiDSP/foundation/math/resampler.hpp>

#include "marker.hpp"
#include "sample_count.hpp"

namespace SushiDSP
{
    namespace
    {
        constexpr float K_FULL_SCALE = 0.9999f;
        constexpr double K_MARKER_LIKENESS = 0.3;
        constexpr float K_FIRST_PEAK_SHARE = 0.7f;
        constexpr double K_RING_SECONDS = 0.2;
        constexpr double K_LARGEST_DRIFT = 1e-3;
        constexpr double K_NEGLIGIBLE_LAG = 0.01;
        constexpr double K_MARGIN_SECONDS = 0.05;
        constexpr double K_NOISE_SECONDS = 0.3;
        constexpr double K_SHORTEST_NOISE_SECONDS = 0.1;
        constexpr double K_GUARD_SECONDS = 0.01;
        constexpr double K_TAIL_SECONDS = 0.05;
        constexpr double K_SMALLEST_LEVEL = 1e-9;

        /// @brief Sets how far over the noise a tail still rings.
        constexpr double K_RINGING_OVER_NOISE = 3.0;

        /// @brief Sets the share of the sweep's level a tail still rings at.
        constexpr double K_RINGING_SHARE = 0.003;

        /// @brief Returns the root mean square of a stretch, the part past the end left out.
        double level_of(const std::vector<float>& samples, std::size_t begin, std::size_t length)
        {
            const std::size_t end = std::min(begin + length, samples.size());
            double energy = 0.0;
            for (std::size_t n = begin; n < end; ++n)
            {
                energy += static_cast<double>(samples[n]) * samples[n];
            }
            return begin < end ? std::sqrt(energy / static_cast<double>(end - begin)) : 0.0;
        }

        /// @brief Returns the place of the first marker, or nothing when neither is there.
        std::optional<std::size_t> find_first_marker(const std::vector<float>& samples,
                                                     const std::vector<float>& marker,
                                                     std::size_t span, std::size_t furthest,
                                                     double sample_rate)
        {
            const std::size_t places = samples.size() - span - marker.size() + 1;
            const std::vector<float> found = agreement(samples, marker, 0, places);
            const float most = *std::max_element(found.begin(), found.end());
            const auto rise = std::find_if(found.begin(), found.end(),
                                           [most](float value)
                                           {
                                               return value >= K_FIRST_PEAK_SHARE * most;
                                           });
            const auto near = std::min<std::ptrdiff_t>(
                found.end() - rise, static_cast<std::ptrdiff_t>(sample_rate / 1000.0));
            const auto first =
                static_cast<std::size_t>(std::max_element(rise, rise + near) - found.begin());
            if (likeness(samples, marker, first) < K_MARKER_LIKENESS)
            {
                return std::nullopt;
            }
            const std::size_t from = first + span - std::min(furthest, first + span);
            const std::vector<float> second = agreement(samples, marker, from, 2 * furthest + 1);
            const auto last =
                from + static_cast<std::size_t>(std::max_element(second.begin(), second.end()) -
                                                second.begin());
            return likeness(samples, marker, last) < K_MARKER_LIKENESS
                       ? std::nullopt
                       : std::optional<std::size_t>(first);
        }

        /// @brief Reads a recording as a clock that ran `ratio` times slower would have made it.
        /// @pre begin lies inside the recording.
        std::vector<float> read_at(const std::vector<float>& samples, std::size_t begin,
                                   std::size_t length, double ratio)
        {
            constexpr std::size_t K_CHUNK = 4096;
            if (ratio == 1.0)
            {
                std::vector<float> same(length, 0.0f);
                const std::size_t count = std::min(length, samples.size() - begin);
                std::copy_n(samples.begin() + static_cast<std::ptrdiff_t>(begin), count,
                            same.begin());
                return same;
            }
            Resampler resampler;
            resampler.prepare(ratio, 1.0, static_cast<std::uint32_t>(K_CHUNK), 0.5);
            std::vector<float> result;
            result.reserve(length + 2 * K_CHUNK);
            std::vector<float> chunk(K_CHUNK);
            std::vector<float> converted(
                resampler.maximum_output_frames(static_cast<std::uint32_t>(K_CHUNK)));
            while (result.size() < length)
            {
                const std::size_t from = std::min(begin, samples.size());
                const std::size_t count = std::min(K_CHUNK, samples.size() - from);
                std::fill(chunk.begin(), chunk.end(), 0.0f);
                std::copy_n(samples.begin() + static_cast<std::ptrdiff_t>(from), count,
                            chunk.begin());
                const std::uint32_t made = resampler.process(
                    chunk.data(), static_cast<std::uint32_t>(K_CHUNK), converted.data(),
                    static_cast<std::uint32_t>(converted.size()));
                result.insert(result.end(), converted.begin(),
                              converted.begin() + static_cast<std::ptrdiff_t>(made));
                begin += K_CHUNK;
            }
            result.resize(length);
            return result;
        }

        /// @brief Aligns a recording by the markers of its tone.
        void align_by_markers(const Recording& recording, const TestTone& tone,
                              AlignedRecording& aligned)
        {
            const std::vector<float>& samples = recording.samples;
            const double rate = tone.sample_rate;
            const std::vector<float> marker = make_marker(rate);
            const std::size_t span = tone.last_marker - tone.first_marker;
            if (samples.size() < span + marker.size())
            {
                aligned.report.status = RecordingStatus::TooShort;
                return;
            }
            const auto furthest =
                static_cast<std::size_t>(std::ceil(K_LARGEST_DRIFT * static_cast<double>(span)));
            const std::optional<std::size_t> first =
                find_first_marker(samples, marker, span, furthest, rate);
            if (!first.has_value())
            {
                aligned.report.status = RecordingStatus::MarkerNotFound;
                return;
            }

            const std::size_t ringing = std::min(marker.size() + samples_in(K_RING_SECONDS, rate),
                                                 samples.size() - *first - span);
            const double lag = lag_between(samples, *first, *first + span, ringing, furthest);
            const double drift = lag / static_cast<double>(span);
            aligned.report.drift_ppm = 1e6 * drift;

            const std::size_t guard = samples_in(K_GUARD_SECONDS, rate);
            const std::size_t quiet_end = *first - std::min(guard, *first);
            const std::size_t quiet = std::min(quiet_end, samples_in(K_NOISE_SECONDS, rate));
            const double sweep_level =
                level_of(samples, *first + tone.sweep_begin - tone.first_marker, tone.sweep_length);
            double noise = 0.0;
            if (quiet >= samples_in(K_SHORTEST_NOISE_SECONDS, rate))
            {
                noise = level_of(samples, quiet_end - quiet, quiet);
                aligned.report.signal_to_noise_db =
                    20.0 * std::log10(std::max(sweep_level, K_SMALLEST_LEVEL) /
                                      std::max(noise, K_SMALLEST_LEVEL));
            }
            const std::size_t last = samples_in(K_TAIL_SECONDS, rate);
            const double tail = level_of(samples, *first + span - furthest - guard - last, last);
            aligned.report.is_tail_cut =
                tail > std::max(K_RINGING_OVER_NOISE * noise, K_RINGING_SHARE * sweep_level);

            const std::size_t margin = samples_in(K_MARGIN_SECONDS, rate);
            const std::size_t length = margin + tone.sweep_length + tone.tail_length;
            aligned.position = *first + tone.sweep_begin - tone.first_marker - margin;
            const double ratio = std::abs(lag) < K_NEGLIGIBLE_LAG ? 1.0 : 1.0 + drift;
            aligned.samples = read_at(samples, aligned.position, length, ratio);
        }
    } // namespace

    AlignedRecording align_recording(const Recording& recording, const TestTone& tone)
    {
        AlignedRecording aligned;
        const std::vector<float>& samples = recording.samples;
        if (std::abs(recording.sample_rate - tone.sample_rate) > 0.5)
        {
            aligned.report.status = RecordingStatus::OtherSampleRate;
            return aligned;
        }
        float peak = 0.0f;
        for (const float sample : samples)
        {
            peak = std::max(peak, std::abs(sample));
            aligned.report.full_scale_samples += std::abs(sample) >= K_FULL_SCALE ? 1u : 0u;
        }
        if (samples.size() <= tone.sweep_length)
        {
            aligned.report.status = RecordingStatus::TooShort;
        }
        else if (peak <= 0.0f)
        {
            aligned.report.status = RecordingStatus::Silent;
        }
        else if (tone.has_markers)
        {
            align_by_markers(recording, tone, aligned);
        }
        else
        {
            const std::size_t last =
                std::min(samples_in(K_TAIL_SECONDS, tone.sample_rate), samples.size());
            aligned.report.is_tail_cut = level_of(samples, samples.size() - last, last) >
                                         K_RINGING_SHARE * level_of(samples, 0, samples.size());
            aligned.samples = samples;
        }
        return aligned;
    }
} // namespace SushiDSP
