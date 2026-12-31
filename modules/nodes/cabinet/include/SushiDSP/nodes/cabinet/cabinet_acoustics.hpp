/**************************************************************************/
/* cabinet_acoustics.hpp                                                  */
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
 * @file cabinet_acoustics.hpp
 * @brief Declares the constants of air and the load it puts on a moving piston.
 * @author Mustafa Garip
 */

#pragma once

#include <complex>

namespace SushiDSP::Acoustics
{
    /// @brief Holds pi.
    inline constexpr double K_PI = 3.14159265358979323846;

    /// @brief Holds the density of air at 20 degrees, in kilograms a cubic metre.
    inline constexpr double K_AIR_DENSITY = 1.2041;

    /// @brief Holds the speed of sound at 20 degrees, in metres a second.
    inline constexpr double K_SOUND_SPEED = 343.0;

    /// @brief Returns the Bessel function of the first kind and order 0.
    double bessel_j0(double x) noexcept;

    /// @brief Returns the Bessel function of the first kind and order 1.
    double bessel_j1(double x) noexcept;

    /// @brief Returns 2 J1(x) / x, which is 1 at zero.
    double jinc(double x) noexcept;

    /// @brief Returns the pressure over the velocity at one face of a round piston in a wide
    /// baffle, in pascal seconds a metre.
    std::complex<double> piston_impedance(double radius_m, double hz) noexcept;
} // namespace SushiDSP::Acoustics
