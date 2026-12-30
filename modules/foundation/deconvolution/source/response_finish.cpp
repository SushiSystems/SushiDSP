/**************************************************************************/
/* response_finish.cpp                                                    */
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
 * @file response_finish.cpp
 * @brief Implements the last steps that make measured responses into files' contents.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/deconvolution/response_finish.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

#include <SushiDSP/foundation/io/response_conditioning.hpp>
#include <SushiDSP/foundation/math/sinc_resampler.hpp>

#include "sample_count.hpp"

namespace SushiDSP
{
    namespace
    {
        constexpr double K_ARRIVAL_WINDOW_SECONDS = 0.02;
        constexpr float K_ARRIVAL_SHARE = 0.05f;
        constexpr double K_READY_LEAD_SECONDS = 0.0005;
        constexpr double K_RAW_LEAD_SECONDS = 0.05;
        constexpr double K_FADE_SECONDS = 0.005;
        constexpr double K_READY_PEAK_DBFS = -0.3;

        /// @brief Orders two samples by their magnitude.
        bool is_smaller(float a, float b)
        {
            return std::abs(a) < std::abs(b);
        }

        /// @brief Copies a response from a place of the recording on, with zeroes where it has none.
        std::vector<float> cut(const MeasuredResponse& response, std::ptrdiff_t begin,
                               std::size_t length)
        {
            std::vector<float> samples(length, 0.0f);
            const std::ptrdiff_t shift = begin - static_cast<std::ptrdiff_t>(response.position);
            for (std::size_t n = 0; n < length; ++n)
            {
                const std::ptrdiff_t from = static_cast<std::ptrdiff_t>(n) + shift;
                if (from >= 0 && from < static_cast<std::ptrdiff_t>(response.samples.size()))
                {
                    samples[n] = response.samples[static_cast<std::size_t>(from)];
                }
            }
            return samples;
        }
    } // namespace

    std::size_t arrival_of(const std::vector<float>& response, double sample_rate)
    {
        const auto peak = std::max_element(response.begin(), response.end(), is_smaller);
        if (peak == response.end())
        {
            return 0;
        }
        const auto window = std::min<std::ptrdiff_t>(
            peak - response.begin(),
            static_cast<std::ptrdiff_t>(samples_in(K_ARRIVAL_WINDOW_SECONDS, sample_rate)));
        const float least = K_ARRIVAL_SHARE * std::abs(*peak);
        const auto first = std::find_if(peak - window, peak,
                                        [least](float sample)
                                        {
                                            return std::abs(sample) >= least;
                                        });
        return static_cast<std::size_t>(first - response.begin());
    }

    std::vector<Ir> finish_responses(const std::vector<MeasuredResponse>& take, double sample_rate,
                                     const ResponseFormat& format)
    {
        const bool is_ready = format.mode == ResponseMode::Ready;
        std::ptrdiff_t arrival = std::numeric_limits<std::ptrdiff_t>::max();
        for (const MeasuredResponse& response : take)
        {
            const std::size_t first = arrival_of(response.samples, sample_rate);
            arrival = std::min(arrival, static_cast<std::ptrdiff_t>(response.position + first));
        }
        const std::ptrdiff_t begin =
            arrival - static_cast<std::ptrdiff_t>(samples_in(
                          is_ready ? K_READY_LEAD_SECONDS : K_RAW_LEAD_SECONDS, sample_rate));

        std::vector<Ir> finished;
        finished.reserve(take.size());
        for (const MeasuredResponse& response : take)
        {
            const std::ptrdiff_t end =
                static_cast<std::ptrdiff_t>(response.position + response.samples.size());
            const std::size_t length = is_ready ? samples_in(format.length_ms / 1000.0, sample_rate)
                                                : static_cast<std::size_t>(end - begin);
            finished.push_back({cut(response, begin, length), sample_rate});
        }
        if (!is_ready)
        {
            return finished;
        }

        float peak = 0.0f;
        for (Ir& response : finished)
        {
            response.samples =
                SincResampler::resample(response.samples, sample_rate, format.sample_rate);
            response.samples.resize(samples_in(format.length_ms / 1000.0, format.sample_rate));
            response.sample_rate = format.sample_rate;
            fade_out(response.samples, samples_in(K_FADE_SECONDS, format.sample_rate));
            peak = std::max(peak, std::abs(*std::max_element(response.samples.begin(),
                                                             response.samples.end(), is_smaller)));
        }
        const float gain = peak > 0.0f
                               ? static_cast<float>(std::pow(10.0, K_READY_PEAK_DBFS / 20.0)) / peak
                               : 1.0f;
        for (Ir& response : finished)
        {
            for (float& sample : response.samples)
            {
                sample *= gain;
            }
        }
        return finished;
    }
} // namespace SushiDSP
