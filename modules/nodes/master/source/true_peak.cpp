/**************************************************************************/
/* true_peak.cpp                                                          */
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
 * @file true_peak.cpp
 * @brief Implements the reader of the peaks that lie between two samples.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/master/true_peak.hpp>

#include <algorithm>
#include <cmath>

namespace SushiDSP
{
    namespace
    {
        /// @brief Counts the points worked out between two samples.
        constexpr std::size_t K_POINTS = 3;

        /// @brief Holds the shape of the Kaiser window over the sinc.
        constexpr double K_WINDOW_SHAPE = 6.0;

        using Points = std::array<std::array<float, TruePeak::K_TAPS>, K_POINTS>;

        /// @brief Returns the modified Bessel function of order zero, by its series.
        double bessel_zero(double x)
        {
            double term = 1.0;
            double sum = 1.0;
            for (int index = 1; index < 32; ++index)
            {
                const double factor = x / (2.0 * index);
                term *= factor * factor;
                sum += term;
            }
            return sum;
        }

        /// @brief Works out the windowed sinc at each point, the taps from the oldest sample on;
        /// each point's taps sum to one.
        Points interpolation_points()
        {
            constexpr double K_PI = 3.14159265358979323846;
            const double half = static_cast<double>(TruePeak::K_TAPS) / 2.0;
            Points points{};
            for (std::size_t point = 0; point < K_POINTS; ++point)
            {
                const double at = half - 1.0 + static_cast<double>(point + 1) / (K_POINTS + 1);
                std::array<double, TruePeak::K_TAPS> taps{};
                double sum = 0.0;
                for (std::size_t tap = 0; tap < TruePeak::K_TAPS; ++tap)
                {
                    const double distance = static_cast<double>(tap) - at;
                    const double turn = distance / half;
                    const double inside = std::max(0.0, 1.0 - turn * turn);
                    const double window = bessel_zero(K_WINDOW_SHAPE * std::sqrt(inside)) /
                                          bessel_zero(K_WINDOW_SHAPE);
                    taps[tap] = window * std::sin(K_PI * distance) / (K_PI * distance);
                    sum += taps[tap];
                }
                for (std::size_t tap = 0; tap < TruePeak::K_TAPS; ++tap)
                {
                    points[point][tap] = static_cast<float>(taps[tap] / sum);
                }
            }
            return points;
        }

        /// @brief Holds the taps; built before main(), so no audio thread builds them.
        const Points K_INTERPOLATION = interpolation_points();
    } // namespace

    float TruePeak::push(float sample) noexcept
    {
        history_[next_] = sample;
        history_[next_ + K_TAPS] = sample;
        next_ = (next_ + 1) % K_TAPS;
        const float* const oldest = history_.data() + next_;

        // The stretch lies between the two middle samples.
        float peak = std::max(std::fabs(oldest[K_TAPS / 2 - 1]), std::fabs(oldest[K_TAPS / 2]));
        for (const std::array<float, K_TAPS>& taps : K_INTERPOLATION)
        {
            float value = 0.0f;
            for (std::size_t tap = 0; tap < K_TAPS; ++tap)
            {
                value += taps[tap] * oldest[tap];
            }
            peak = std::max(peak, std::fabs(value));
        }
        return peak;
    }

    void TruePeak::reset() noexcept
    {
        history_.fill(0.0f);
        next_ = 0;
    }
} // namespace SushiDSP
