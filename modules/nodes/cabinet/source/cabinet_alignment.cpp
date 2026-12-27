/**************************************************************************/
/* cabinet_alignment.cpp                                                  */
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
 * @file cabinet_alignment.cpp
 * @brief Implements the alignment of a cabinet's responses.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cabinet_alignment.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds how one response stands to another.
        struct Agreement
        {
                double delay;  ///< Holds the samples that put it in step; may be negative.
                bool inverted; ///< Tells that its polarity is the other one.
        };

        /// @brief Multiplies a signal with another one delayed by whole samples, and adds up.
        double correlation(const std::vector<float>& reference, const std::vector<float>& other,
                           std::ptrdiff_t delay)
        {
            const auto reference_size = static_cast<std::ptrdiff_t>(reference.size());
            const auto other_size = static_cast<std::ptrdiff_t>(other.size());
            const std::ptrdiff_t first = std::max<std::ptrdiff_t>(0, delay);
            const std::ptrdiff_t last = std::min(reference_size, other_size + delay);
            double sum = 0.0;
            for (std::ptrdiff_t i = first; i < last; ++i)
            {
                sum += static_cast<double>(reference[static_cast<std::size_t>(i)]) *
                       other[static_cast<std::size_t>(i - delay)];
            }
            return sum;
        }

        /// @brief Finds the delay at which two signals agree best, to a fraction of a sample.
        Agreement agreement(const std::vector<float>& reference, const std::vector<float>& other,
                            std::ptrdiff_t reach)
        {
            std::ptrdiff_t best = 0;
            double peak = 0.0;
            for (std::ptrdiff_t delay = -reach; delay <= reach; ++delay)
            {
                const double value = correlation(reference, other, delay);
                if (std::abs(value) > std::abs(peak))
                {
                    peak = value;
                    best = delay;
                }
            }

            // A parabola through the peak and its neighbours gives the fraction.
            const double before = correlation(reference, other, best - 1);
            const double after = correlation(reference, other, best + 1);
            const double bend = before - 2.0 * peak + after;
            const double fraction = bend != 0.0 ? 0.5 * (before - after) / bend : 0.0;
            return {static_cast<double>(best) + std::clamp(fraction, -0.5, 0.5), peak < 0.0};
        }
    } // namespace

    CabinetDesign align_to_first(CabinetDesign design, const CabinetSources& sources,
                                 double sample_rate)
    {
        const std::size_t listed = std::min(design.responses.size(), sources.size());
        const double per_ms = sample_rate / 1000.0;
        const auto reach =
            static_cast<std::ptrdiff_t>(CabinetResponse::K_LONGEST_DELAY_MS * per_ms);

        std::optional<std::size_t> first;
        std::vector<float> reference;
        std::vector<double> delays(listed, 0.0);
        double earliest = 0.0;
        for (std::size_t index = 0; index < listed; ++index)
        {
            if (sources[index] == nullptr)
            {
                continue;
            }
            std::vector<float> shaped = shape_response(design.responses[index], *sources[index]);
            if (!first.has_value())
            {
                first = index;
                reference = std::move(shaped);
                continue;
            }
            const Agreement found = agreement(reference, shaped, reach);
            delays[index] = found.delay;
            earliest = std::min(earliest, found.delay);
            design.responses[index].inverted = found.inverted != design.responses[*first].inverted;
        }
        for (std::size_t index = 0; index < listed; ++index)
        {
            if (sources[index] != nullptr)
            {
                design.responses[index].delay_ms =
                    static_cast<float>((delays[index] - earliest) / per_ms);
            }
        }
        return within_limits(std::move(design));
    }
} // namespace SushiDSP
