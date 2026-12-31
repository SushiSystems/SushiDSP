/**************************************************************************/
/* sphere_diffraction.hpp                                                 */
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
 * @file sphere_diffraction.hpp
 * @brief Declares how sound that starts on a box bends round it.
 * @author Mustafa Garip
 */

#pragma once

#include <complex>
#include <cstddef>
#include <vector>

namespace SushiDSP
{
    /// @brief Computes how a point source on a rigid sphere is heard outside it, over the same
    /// source in a wide baffle at the end of the shortest way round. Control thread only.
    /// @see docs/design/SUSHIDSP/COMPUTED_CABINETS.md
    class SphereDiffraction
    {
        public:
            /// @brief Holds how many angles a spectrum lists, from 0 to pi.
            static constexpr std::size_t K_ANGLES = 61;

            /// @brief Binds the sphere to one listener.
            /// @param radius_m The sphere's radius.
            /// @param height_m How far above the sphere the listener is.
            SphereDiffraction(double radius_m, double height_m);

            /// @brief Returns the angle between the source and the listener at which the shortest
            /// way round the sphere is as long as a given one.
            double angle_for(double path_m) const noexcept;

            /// @brief Computes the gain at every listed angle for one frequency.
            std::vector<std::complex<double>> gains(double hz) const;

            /// @brief Reads a gain between the listed angles.
            static std::complex<double> gain_at(const std::vector<std::complex<double>>& gains,
                                                double angle) noexcept;

        private:
            /// @brief Returns the length of the shortest way round to an angle.
            double path_to(double angle) const noexcept;

            double radius_;
            double receiver_;              ///< Holds the listener's distance from the middle.
            std::vector<double> legendre_; ///< Holds the polynomials, angle by angle.
    };
} // namespace SushiDSP
