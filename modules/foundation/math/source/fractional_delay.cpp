/**************************************************************************/
/* fractional_delay.cpp                                                   */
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
 * @file fractional_delay.cpp
 * @brief Implements the delay of a finite signal by a Thiran all-pass.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/math/fractional_delay.hpp>

#include <algorithm>
#include <array>
#include <cmath>

namespace SushiDSP
{
    namespace
    {
        constexpr int K_LARGEST_ORDER = 3;

        /// @brief Holds the denominator of an all-pass whose numerator is its mirror image.
        struct AllPass
        {
                int order;
                std::array<double, K_LARGEST_ORDER + 1> taps;
        };

        /// @brief Designs the all-pass that is maximally flat at a delay.
        /// @param delay The delay in samples, within half a sample of the order or below it.
        AllPass design(int order, double delay)
        {
            AllPass filter{order, {1.0, 0.0, 0.0, 0.0}};
            double binomial = 1.0;
            for (int k = 1; k <= order; ++k)
            {
                binomial = -binomial * (order - k + 1) / k;
                double product = 1.0;
                for (int n = 0; n <= order; ++n)
                {
                    product *= (delay - order + n) / (delay - order + k + n);
                }
                filter.taps[static_cast<std::size_t>(k)] = binomial * product;
            }
            return filter;
        }
    } // namespace

    std::vector<float> delayed(const std::vector<float>& signal, double delay_samples,
                               std::size_t length)
    {
        constexpr double K_WHOLE = 1e-6;
        const double nearest = std::round(delay_samples);
        const bool whole = std::abs(delay_samples - nearest) < K_WHOLE;
        const int order = std::clamp(static_cast<int>(nearest), 1, K_LARGEST_ORDER);
        const double shift = whole ? nearest : std::max(0.0, nearest - order);

        std::vector<float> result(length, 0.0f);
        const std::size_t first = std::min(static_cast<std::size_t>(shift), length);
        const std::size_t count = std::min(signal.size(), length - first);
        std::copy_n(signal.begin(), count, result.begin() + static_cast<std::ptrdiff_t>(first));
        if (whole)
        {
            return result;
        }

        const AllPass filter = design(order, delay_samples - shift);
        std::array<double, K_LARGEST_ORDER + 1> x{};
        std::array<double, K_LARGEST_ORDER + 1> y{};
        for (float& sample : result)
        {
            std::copy_backward(x.begin(), x.end() - 1, x.end());
            std::copy_backward(y.begin(), y.end() - 1, y.end());
            x[0] = sample;
            y[0] = filter.taps[static_cast<std::size_t>(order)] * x[0];
            for (int k = 1; k <= order; ++k)
            {
                const auto tap = static_cast<std::size_t>(k);
                y[0] += filter.taps[static_cast<std::size_t>(order - k)] * x[tap] -
                        filter.taps[tap] * y[tap];
            }
            sample = static_cast<float>(y[0]);
        }
        return result;
    }
} // namespace SushiDSP
