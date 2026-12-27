/**************************************************************************/
/* potentiometer_taper.hpp                                                */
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
 * @file potentiometer_taper.hpp
 * @brief Defines the exponential audio taper named by its fraction at half rotation.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cmath>

namespace SushiDSP
{
    /// @brief The fraction an "A" potentiometer passes at half rotation, the common 15 % part.
    inline constexpr double K_AUDIO_TAPER_MIDPOINT_FRACTION = 0.15;

    /// @brief Returns the electrical position of an audio-taper pot at one rotation.
    /// @param rotation Shaft position in [0, 1].
    /// @param midpoint_fraction The electrical position at half rotation.
    /// @pre 0 < midpoint_fraction < 0.5.
    /// @return (b^n - 1) / (b - 1) with b = ((1 - m) / m)^2: 0 at rest, m at noon and 1 wide open.
    inline double audio_taper_position(double rotation,
                                       double midpoint_fraction = K_AUDIO_TAPER_MIDPOINT_FRACTION)
    {
        const double root = (1.0 - midpoint_fraction) / midpoint_fraction;
        const double base = root * root;
        return (std::pow(base, rotation) - 1.0) / (base - 1.0);
    }
} // namespace SushiDSP
