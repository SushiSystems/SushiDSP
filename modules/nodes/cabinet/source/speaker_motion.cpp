/**************************************************************************/
/* speaker_motion.cpp                                                     */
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
 * @file speaker_motion.cpp
 * @brief Implements the figures of a loudspeaker that is driven hard.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/speaker_motion.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_acoustics.hpp>
#include <SushiDSP/nodes/cabinet/cavity_model.hpp>
#include <SushiDSP/nodes/cabinet/speaker_model.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the impedance the power of a speaker is given for, in ohms.
        constexpr double K_NOMINAL_OHM = 8.0;

        /// @brief Holds the way past the data sheet's excursion at which 30 % of the motor is
        /// lost: a quarter of an 8 mm gap.
        constexpr double K_PAST_GAP_M = 0.002;
    } // namespace

    std::optional<SpeakerMotion> speaker_motion_of(const CabinetBuild& build)
    {
        const auto computed = std::find_if(build.speakers.begin(), build.speakers.end(),
                                           [](const CabinetSpeaker& speaker)
                                           {
                                               return speaker.file.empty();
                                           });
        const SpeakerModel* const model =
            computed != build.speakers.end() ? find_speaker_model(computed->model) : nullptr;
        if (model == nullptr || build.power_watts <= 0.0f)
        {
            return std::nullopt;
        }
        const double speakers = static_cast<double>(build.speakers.size());
        SpeakerMotion motion;
        motion.volts =
            std::sqrt(2.0 * static_cast<double>(build.power_watts) / speakers * K_NOMINAL_OHM);
        motion.resistance_ohm = model->resistance_ohm;
        motion.motor_tm = model->motor_tm;
        motion.mass_kg = model->moving_mass_kg;
        motion.damping = 2.0 * Acoustics::K_PI * model->resonance_hz * model->moving_mass_kg /
                         model->mechanical_q;
        motion.stiffness = model->suspension_stiffness();
        if (build.back_opening <= 0.0f)
        {
            const double speed = Acoustics::K_SOUND_SPEED * model->cone_area_m2;
            motion.stiffness += Acoustics::K_AIR_DENSITY * speed * speed * speakers /
                                CavityModel(build, {}).volume_m3();
        }
        motion.excursion_m = model->linear_excursion_m + K_PAST_GAP_M;
        return motion;
    }
} // namespace SushiDSP
