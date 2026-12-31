/**************************************************************************/
/* speaker_model.hpp                                                      */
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
 * @file speaker_model.hpp
 * @brief Declares the loudspeakers a computed cabinet is built from.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <complex>
#include <cstddef>
#include <string>

namespace SushiDSP
{
    /// @brief Holds one loudspeaker as its data sheet gives it.
    struct SpeakerModel
    {
            const char* id;            ///< Names the speaker in a recipe.
            const char* name;          ///< Names the speaker on screen.
            const char* character;     ///< Says in a few words what it sounds like.
            int inches;                ///< Holds the nominal size.
            double resonance_hz;       ///< Holds the resonance in free air.
            double resistance_ohm;     ///< Holds the voice coil's resistance.
            double inductance_h;       ///< Holds the voice coil's inductance at 1 kHz.
            double mechanical_q;       ///< Holds the resonance's quality without the motor.
            double motor_tm;           ///< Holds the motor's strength, Bl.
            double moving_mass_kg;     ///< Holds the moving mass, the air in free air included.
            double cone_area_m2;       ///< Holds the area that moves air.
            double coil_diameter_m;    ///< Holds the voice coil's diameter.
            double coil_mass_kg;       ///< Holds the mass of the coil with its former.
            double linear_excursion_m; ///< Holds how far the coil stays in the gap, one way.

            /// @brief Returns the radius of a disc with the cone's area.
            double cone_radius_m() const noexcept;

            /// @brief Returns the stiffness of the suspension, in newtons a metre.
            double suspension_stiffness() const noexcept;

            /// @brief Returns how hard the air in the basket's windows is to move: the pressure for
            /// a flow that grows by 1 cubic metre a second in a second.
            double window_mass() const noexcept;

            /// @brief Returns the voice coil's impedance while the cone is held still.
            std::complex<double> blocked_impedance(double hz) const noexcept;
    };

    /// @brief Counts the shipped loudspeakers.
    inline constexpr std::size_t K_SPEAKER_MODEL_COUNT = 10;

    /// @brief Lists the shipped loudspeakers.
    const std::array<SpeakerModel, K_SPEAKER_MODEL_COUNT>& speaker_models() noexcept;

    /// @brief Finds a loudspeaker by its id.
    /// @return The speaker, or nullptr when none carries the id.
    const SpeakerModel* find_speaker_model(const std::string& id) noexcept;
} // namespace SushiDSP
