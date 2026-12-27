/**************************************************************************/
/* tabulated_soft_transition.hpp                                          */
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
 * @file tabulated_soft_transition.hpp
 * @brief Declares the softplus pair read from a table, for solves that run at every sample.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <array>
#include <cstddef>

namespace SushiDSP::models
{
    /// @brief The argument the table starts at; softplus is under 1e-17 below it.
    inline constexpr double K_SOFT_TRANSITION_LOW = -40.0;

    /// @brief The argument the table ends at; softplus is the argument itself above it.
    inline constexpr double K_SOFT_TRANSITION_HIGH = 30.0;

    /// @brief How many polynomials cover one unit of the argument.
    inline constexpr double K_SOFT_TRANSITION_DENSITY = 8.0;

    /// @brief How many polynomials the table holds.
    inline constexpr std::size_t K_SOFT_TRANSITION_COUNT = static_cast<std::size_t>(
        (K_SOFT_TRANSITION_HIGH - K_SOFT_TRANSITION_LOW) * K_SOFT_TRANSITION_DENSITY);

    /// @brief The coefficients of softplus over one interval, the constant first.
    using SoftTransitionPolynomial = std::array<double, 6>;

    /// @brief Softplus as quintics that meet in value, slope and curvature.
    extern const std::array<SoftTransitionPolynomial, K_SOFT_TRANSITION_COUNT>
        K_SOFT_TRANSITION_TABLE;

    /// @brief Evaluates softplus and its derivative from the table, within 1e-9 of
    /// softplus_and_logistic(). Audio-thread safe.
    /// @param t Argument in the units of the caller's transition scale; finite.
    /// @param softplus_value Receives ln(1 + exp(t)).
    /// @param logistic_value Receives the slope of the same polynomial.
    inline void tabulated_softplus_and_logistic(double t, double& softplus_value,
                                                double& logistic_value)
    {
        if (!(t > K_SOFT_TRANSITION_LOW))
        {
            softplus_value = 0.0;
            logistic_value = 0.0;
            return;
        }
        if (t >= K_SOFT_TRANSITION_HIGH)
        {
            softplus_value = t;
            logistic_value = 1.0;
            return;
        }
        const double position = (t - K_SOFT_TRANSITION_LOW) * K_SOFT_TRANSITION_DENSITY;
        const auto interval = static_cast<std::size_t>(static_cast<int>(position));
        const double x = position - static_cast<double>(static_cast<int>(position));
        const SoftTransitionPolynomial& c = K_SOFT_TRANSITION_TABLE[interval];
        softplus_value = c[0] + x * (c[1] + x * (c[2] + x * (c[3] + x * (c[4] + x * c[5]))));
        logistic_value =
            K_SOFT_TRANSITION_DENSITY *
            (c[1] + x * (2.0 * c[2] + x * (3.0 * c[3] + x * (4.0 * c[4] + x * 5.0 * c[5]))));
    }
} // namespace SushiDSP::models
