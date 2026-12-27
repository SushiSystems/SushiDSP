/**************************************************************************/
/* tabulated_soft_transition.cpp                                          */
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
 * @file tabulated_soft_transition.cpp
 * @brief Builds the table of softplus at compile time.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/models/tabulated_soft_transition.hpp>

namespace SushiDSP::models
{
    namespace
    {
        /// @brief Softplus and its first two derivatives at one argument.
        struct Knot
        {
                double value;     ///< ln(1 + exp(t)).
                double slope;     ///< 1 / (1 + exp(-t)).
                double curvature; ///< The slope of the slope.
        };

        /// @brief Returns exp(-t) for t of 0 or more, from the series of exp(-t / 64).
        constexpr double decaying_exponential(double t)
        {
            const double x = -t / 64.0;
            double term = 1.0;
            double sum = 1.0;
            for (int order = 1; order < 16; ++order)
            {
                term *= x / order;
                sum += term;
            }
            for (int doubling = 0; doubling < 6; ++doubling)
            {
                sum *= sum;
            }
            return sum;
        }

        /// @brief Returns ln(1 + x) for x in [0, 1], from the series of the inverse hyperbolic
        /// tangent.
        constexpr double log_one_plus(double x)
        {
            const double ratio = x / (2.0 + x);
            double power = ratio;
            double sum = 0.0;
            for (int order = 1; order < 36; order += 2)
            {
                sum += power / order;
                power *= ratio * ratio;
            }
            return 2.0 * sum;
        }

        /// @brief Returns the knot at one argument; softplus(t) is t + softplus(-t).
        constexpr Knot knot_at(double t)
        {
            const double exponential = decaying_exponential(t < 0.0 ? -t : t);
            const double tail = log_one_plus(exponential);
            const double small = exponential / (1.0 + exponential);
            return {t < 0.0 ? tail : t + tail, t < 0.0 ? small : 1.0 - small,
                    small * (1.0 - small)};
        }

        /// @brief Returns the quintic that takes both knots' values, slopes and curvatures over an
        /// interval stretched to [0, 1].
        constexpr SoftTransitionPolynomial between(const Knot& low, const Knot& high)
        {
            constexpr double K_SPACING = 1.0 / K_SOFT_TRANSITION_DENSITY;
            const double slope = K_SPACING * low.slope;
            const double curvature = K_SPACING * K_SPACING * low.curvature;
            const double value_left = high.value - low.value - slope - 0.5 * curvature;
            const double slope_left = K_SPACING * high.slope - slope - curvature;
            const double curvature_left = K_SPACING * K_SPACING * high.curvature - curvature;
            return {low.value,
                    slope,
                    0.5 * curvature,
                    10.0 * value_left - 4.0 * slope_left + 0.5 * curvature_left,
                    -15.0 * value_left + 7.0 * slope_left - curvature_left,
                    6.0 * value_left - 3.0 * slope_left + 0.5 * curvature_left};
        }

        /// @brief Returns the whole table.
        constexpr std::array<SoftTransitionPolynomial, K_SOFT_TRANSITION_COUNT> make_table()
        {
            std::array<SoftTransitionPolynomial, K_SOFT_TRANSITION_COUNT> table{};
            Knot low = knot_at(K_SOFT_TRANSITION_LOW);
            for (std::size_t index = 0; index < K_SOFT_TRANSITION_COUNT; ++index)
            {
                const Knot high = knot_at(K_SOFT_TRANSITION_LOW + static_cast<double>(index + 1) /
                                                                      K_SOFT_TRANSITION_DENSITY);
                table[index] = between(low, high);
                low = high;
            }
            return table;
        }
    } // namespace

    constexpr std::array<SoftTransitionPolynomial, K_SOFT_TRANSITION_COUNT>
        K_SOFT_TRANSITION_TABLE = make_table();
} // namespace SushiDSP::models
