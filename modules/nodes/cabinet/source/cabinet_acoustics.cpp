/**************************************************************************/
/* cabinet_acoustics.cpp                                                  */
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
 * @file cabinet_acoustics.cpp
 * @brief Implements the Bessel functions and the load of air on a piston.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>

#include <cmath>

namespace SushiDSP::Acoustics
{
    namespace
    {
        /// @brief Holds the argument the power series is left at for the far form.
        constexpr double K_SERIES_LIMIT = 12.0;

        /// @brief Counts the terms of the power series.
        constexpr int K_SERIES_TERMS = 36;

        /// @brief Adds up the power series of order 0 or 1.
        double series(double x, int order) noexcept
        {
            const double quarter = 0.25 * x * x;
            double term = order == 0 ? 1.0 : 0.5 * x;
            double sum = term;
            for (int k = 1; k < K_SERIES_TERMS; ++k)
            {
                term *= -quarter / (static_cast<double>(k) * static_cast<double>(k + order));
                sum += term;
            }
            return sum;
        }

        /// @brief Returns the first Struve function, after Aarts and Janssen.
        double struve_h1(double x) noexcept
        {
            return 2.0 / K_PI - bessel_j0(x) + (16.0 / K_PI - 5.0) * std::sin(x) / x +
                   (12.0 - 36.0 / K_PI) * (1.0 - std::cos(x)) / (x * x);
        }
    } // namespace

    double bessel_j0(double x) noexcept
    {
        const double size = std::fabs(x);
        if (size < K_SERIES_LIMIT)
        {
            return series(size, 0);
        }
        const double inverse = 1.0 / size;
        const double even = 1.0 - 9.0 / 128.0 * inverse * inverse;
        const double odd = (-1.0 / 8.0 + 225.0 / 3072.0 * inverse * inverse) * inverse;
        const double phase = size - 0.25 * K_PI;
        return std::sqrt(2.0 / (K_PI * size)) * (even * std::cos(phase) - odd * std::sin(phase));
    }

    double bessel_j1(double x) noexcept
    {
        const double size = std::fabs(x);
        const double sign = x < 0.0 ? -1.0 : 1.0;
        if (size < K_SERIES_LIMIT)
        {
            return sign * series(size, 1);
        }
        const double inverse = 1.0 / size;
        const double even = 1.0 + 15.0 / 128.0 * inverse * inverse;
        const double odd = (3.0 / 8.0 - 315.0 / 3072.0 * inverse * inverse) * inverse;
        const double phase = size - 0.75 * K_PI;
        return sign * std::sqrt(2.0 / (K_PI * size)) *
               (even * std::cos(phase) - odd * std::sin(phase));
    }

    double jinc(double x) noexcept
    {
        return std::fabs(x) < 1e-6 ? 1.0 : 2.0 * bessel_j1(x) / x;
    }

    std::complex<double> piston_impedance(double radius_m, double hz) noexcept
    {
        // The Struve approximation loses its digits below this argument, where the limit holds.
        constexpr double K_SMALLEST = 1e-2;
        const double x = 4.0 * K_PI * hz / K_SOUND_SPEED * radius_m;
        const double resistance = x < K_SMALLEST ? x * x / 8.0 : 1.0 - jinc(x);
        const double reactance = x < K_SMALLEST ? 4.0 * x / (3.0 * K_PI) : 2.0 * struve_h1(x) / x;
        return K_AIR_DENSITY * K_SOUND_SPEED * std::complex<double>(resistance, reactance);
    }
} // namespace SushiDSP::Acoustics
