/**************************************************************************/
/* speaker_motion.hpp                                                     */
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
 * @file speaker_motion.hpp
 * @brief Holds the figures of a loudspeaker that is driven hard.
 * @author Mustafa Garip
 */

#pragma once

#include <optional>

#include <SushiDSP/nodes/cabinet/cabinet_build.hpp>

namespace SushiDSP
{
    /// @brief Holds the motor and the suspension of one speaker inside its box.
    struct SpeakerMotion
    {
            double volts = 0.0;          ///< Holds the peak voltage of a full-scale sample.
            double resistance_ohm = 1.0; ///< Holds the voice coil's resistance.
            double motor_tm = 1.0;       ///< Holds the motor's strength at rest.
            double mass_kg = 1.0;        ///< Holds the moving mass.
            double damping = 0.0;        ///< Holds the friction, in newton seconds a metre.
            double stiffness = 1.0;      ///< Holds the suspension's and the box's stiffness.
            double excursion_m = 1.0;    ///< Holds where the motor has lost 30 % of its strength.
    };

    /// @brief Returns how the first computed speaker of a cabinet moves.
    /// @return Nothing for a cabinet without power or without a computed speaker.
    std::optional<SpeakerMotion> speaker_motion_of(const CabinetBuild& build);
} // namespace SushiDSP
