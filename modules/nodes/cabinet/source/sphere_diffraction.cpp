/**************************************************************************/
/* sphere_diffraction.cpp                                                 */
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
 * @file sphere_diffraction.cpp
 * @brief Implements the sound of a point source on a rigid sphere.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/sphere_diffraction.hpp>

#include <algorithm>
#include <cmath>

#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>

namespace SushiDSP
{
    namespace
    {
        using Complex = std::complex<double>;

        /// @brief Holds the highest frequency a gain is computed for.
        constexpr double K_HIGHEST_HZ = 20000.0;

        /// @brief Holds the nearest a listener comes to the middle, over the radius.
        constexpr double K_NEAREST = 1.05;

        /// @brief Returns how many terms of the series are heard.
        std::size_t terms_for(double size, double distance) noexcept
        {
            return static_cast<std::size_t>(1.2 * size + 30.0 + 6.0 / std::log(distance));
        }

        /// @brief Returns the angle that stands at a place of the list.
        double angle_at(std::size_t place) noexcept
        {
            return Acoustics::K_PI * static_cast<double>(place) /
                   static_cast<double>(SphereDiffraction::K_ANGLES - 1u);
        }

        /// @brief Returns the ratio of each outgoing wave function to the one before it.
        std::vector<Complex> ratios(double argument, std::size_t terms)
        {
            std::vector<Complex> result(terms + 1);
            result[0] = Complex(1.0 / argument, 1.0);
            for (std::size_t n = 1; n < result.size(); ++n)
            {
                result[n] = static_cast<double>(2 * n + 1) / argument - 1.0 / result[n - 1];
            }
            return result;
        }
    } // namespace

    SphereDiffraction::SphereDiffraction(double radius_m, double height_m)
        : radius_(radius_m), receiver_(std::max(radius_m + height_m, K_NEAREST * radius_m))
    {
        const double largest = 2.0 * Acoustics::K_PI * K_HIGHEST_HZ / Acoustics::K_SOUND_SPEED;
        const std::size_t terms = terms_for(largest * radius_, receiver_ / radius_);
        legendre_.resize((terms + 1) * K_ANGLES);
        for (std::size_t place = 0; place < K_ANGLES; ++place)
        {
            const double x = std::cos(angle_at(place));
            double before = 1.0;
            double now = x;
            legendre_[place] = before;
            for (std::size_t n = 1; n <= terms; ++n)
            {
                legendre_[n * K_ANGLES + place] = now;
                const double next =
                    (static_cast<double>(2 * n + 1) * x * now - static_cast<double>(n) * before) /
                    static_cast<double>(n + 1);
                before = now;
                now = next;
            }
        }
    }

    double SphereDiffraction::path_to(double angle) const noexcept
    {
        const double shadow = std::acos(radius_ / receiver_);
        if (angle <= shadow)
        {
            return std::sqrt(radius_ * radius_ + receiver_ * receiver_ -
                             2.0 * radius_ * receiver_ * std::cos(angle));
        }
        return std::sqrt(receiver_ * receiver_ - radius_ * radius_) + radius_ * (angle - shadow);
    }

    double SphereDiffraction::angle_for(double path_m) const noexcept
    {
        const double tangent = std::sqrt(receiver_ * receiver_ - radius_ * radius_);
        if (path_m >= tangent)
        {
            return std::min(std::acos(radius_ / receiver_) + (path_m - tangent) / radius_,
                            Acoustics::K_PI);
        }
        const double cosine = (radius_ * radius_ + receiver_ * receiver_ - path_m * path_m) /
                              (2.0 * radius_ * receiver_);
        return std::acos(std::clamp(cosine, -1.0, 1.0));
    }

    std::vector<Complex> SphereDiffraction::gains(double hz) const
    {
        const double wavenumber =
            2.0 * Acoustics::K_PI * std::min(hz, K_HIGHEST_HZ) / Acoustics::K_SOUND_SPEED;
        const double size = wavenumber * radius_;
        const double heard = wavenumber * receiver_;
        const std::size_t terms =
            std::min(terms_for(size, receiver_ / radius_), legendre_.size() / K_ANGLES);
        const std::vector<Complex> surface = ratios(size, terms);
        const std::vector<Complex> outside = ratios(heard, terms);
        std::vector<double> real(K_ANGLES, 0.0);
        std::vector<double> imaginary(K_ANGLES, 0.0);
        Complex wave = std::polar(radius_ / receiver_, size - heard);
        for (std::size_t n = 0; n < terms; ++n)
        {
            const Complex strength = static_cast<double>(2 * n + 1) * wave /
                                     (static_cast<double>(n) / size - surface[n]);
            const double* const polynomial = legendre_.data() + n * K_ANGLES;
            for (std::size_t place = 0; place < K_ANGLES; ++place)
            {
                real[place] += strength.real() * polynomial[place];
                imaginary[place] += strength.imag() * polynomial[place];
            }
            wave *= outside[n] / surface[n];
        }
        std::vector<Complex> result(K_ANGLES);
        for (std::size_t place = 0; place < K_ANGLES; ++place)
        {
            const double path = path_to(angle_at(place));
            result[place] = Complex(real[place], imaginary[place]) *
                            std::polar(-0.5 * path / (size * radius_), wavenumber * path);
        }
        return result;
    }

    Complex SphereDiffraction::gain_at(const std::vector<Complex>& gains, double angle) noexcept
    {
        const double place =
            std::clamp(angle / Acoustics::K_PI, 0.0, 1.0) * static_cast<double>(K_ANGLES - 1u);
        const std::size_t before = std::min(static_cast<std::size_t>(place), K_ANGLES - 2u);
        const double share = place - static_cast<double>(before);
        return gains[before] * (1.0 - share) + gains[before + 1] * share;
    }
} // namespace SushiDSP
