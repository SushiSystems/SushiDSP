/**************************************************************************/
/* cabinet_render.cpp                                                     */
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
 * @file cabinet_render.cpp
 * @brief Implements the rendering of a cabinet's recipe into one response.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cabinet_render.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include <SushiDSP/foundation/io/response_conditioning.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>
#include <SushiDSP/foundation/math/fractional_delay.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_convolver.hpp>

namespace SushiDSP
{
    namespace
    {
        constexpr double K_BUTTERWORTH = 0.70710678118654752;
        constexpr double K_HIGHEST_CORNER = 0.45;

        static_assert(CabinetResponse::K_LONGEST_MS == CabinetConvolver::K_LONGEST_RESPONSE_MS,
                      "a response reaches as far as a cabinet plays");

        /// @brief Converts milliseconds to whole samples.
        std::size_t samples_of(double milliseconds, double sample_rate)
        {
            return static_cast<std::size_t>(milliseconds * sample_rate / 1000.0);
        }

        /// @brief Converts decibels to a gain.
        double gain_of(float decibels)
        {
            return std::pow(10.0, static_cast<double>(decibels) / 20.0);
        }

        /// @brief Runs a filter over a response.
        void run(Biquad filter, std::vector<float>& samples)
        {
            for (float& sample : samples)
            {
                sample = filter.process_sample(sample);
            }
        }

        /// @brief Applies the cuts that are not at zero, each of 12 dB an octave.
        void cut(std::vector<float>& samples, float low_hz, float high_hz, double sample_rate)
        {
            if (low_hz > 0.0f)
            {
                Biquad filter;
                filter.set_high_pass(sample_rate, low_hz, K_BUTTERWORTH);
                run(filter, samples);
            }
            if (high_hz > 0.0f)
            {
                Biquad filter;
                filter.set_low_pass(sample_rate,
                                    std::min<double>(high_hz, K_HIGHEST_CORNER * sample_rate),
                                    K_BUTTERWORTH);
                run(filter, samples);
            }
        }

        /// @brief Drops the silent end of a response and keeps one sample at the least.
        void drop_silent_end(std::vector<float>& samples)
        {
            const auto last = std::find_if(samples.rbegin(), samples.rend(),
                                           [](float sample)
                                           {
                                               return sample != 0.0f;
                                           });
            const auto kept = static_cast<std::size_t>(samples.rend() - last);
            samples.resize(std::max<std::size_t>(kept, 1u));
        }
    } // namespace

    std::vector<float> shape_response(const CabinetResponse& response, const CabinetSource& source)
    {
        const double rate = source.sample_rate;
        const std::size_t start =
            std::min(samples_of(response.start_ms, rate), source.samples.size());
        const std::size_t length =
            std::min(samples_of(response.length_ms, rate), source.samples.size() - start);
        const auto first = source.samples.begin() + static_cast<std::ptrdiff_t>(start);
        std::vector<float> samples(first, first + static_cast<std::ptrdiff_t>(length));
        fade_out(samples, samples_of(response.fade_ms, rate));
        for (float& sample : samples)
        {
            sample = static_cast<float>(sample * source.gain);
        }
        if (response.low_cut_hz > 0.0f || response.high_cut_hz > 0.0f)
        {
            // A filter rings on past the end of the piece.
            samples.resize(CabinetConvolver::longest_response(rate), 0.0f);
            cut(samples, response.low_cut_hz, response.high_cut_hz, rate);
        }
        return samples;
    }

    Ir render_cabinet(const CabinetDesign& design, const CabinetSources& sources,
                      double sample_rate)
    {
        const std::size_t listed = std::min(design.responses.size(), sources.size());
        bool found = false;
        bool soloed = false;
        for (std::size_t index = 0; index < listed; ++index)
        {
            found = found || sources[index] != nullptr;
            soloed = soloed || (sources[index] != nullptr && design.responses[index].soloed);
        }
        if (!found)
        {
            return Ir{{1.0f}, sample_rate};
        }

        const std::size_t longest = CabinetConvolver::longest_response(sample_rate);
        std::size_t reach = 0;
        std::vector<float> sum(longest, 0.0f);
        for (std::size_t index = 0; index < listed; ++index)
        {
            const CabinetResponse& response = design.responses[index];
            if (sources[index] == nullptr || response.muted || (soloed && !response.soloed))
            {
                continue;
            }
            const double delay = static_cast<double>(response.delay_ms) * sample_rate / 1000.0;
            const std::vector<float> shaped = shape_response(response, *sources[index]);
            const std::vector<float> placed = delayed(shaped, delay, longest);
            const double gain = gain_of(response.level_db) * (response.inverted ? -1.0 : 1.0);
            for (std::size_t i = 0; i < longest; ++i)
            {
                sum[i] += static_cast<float>(placed[i] * gain);
            }
            reach = std::max(reach, shaped.size() + static_cast<std::size_t>(std::ceil(delay)));
        }

        cut(sum, design.low_cut_hz, design.high_cut_hz, sample_rate);
        const double level = gain_of(design.level_db);
        for (float& sample : sum)
        {
            sample = static_cast<float>(sample * level);
        }
        if (reach > longest)
        {
            fade_out(sum, samples_of(CabinetResponse{}.fade_ms, sample_rate));
        }
        drop_silent_end(sum);
        return Ir{std::move(sum), sample_rate};
    }
} // namespace SushiDSP
