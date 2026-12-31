/**************************************************************************/
/* cabinet_field.hpp                                                      */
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
 * @file cabinet_field.hpp
 * @brief Declares what a microphone hears of a moving cabinet.
 * @author Mustafa Garip
 */

#pragma once

#include <complex>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_build.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_motion.hpp>
#include <SushiDSP/nodes/cabinet/computed_microphone.hpp>

namespace SushiDSP
{
    /// @brief Computes the sound pressure a microphone hears for 1 V on the speakers, in pascal, at
    /// every solved frequency. Every part that moves is heard along the shortest way round the box.
    /// Control thread only.
    /// @see docs/design/SUSHIDSP/COMPUTED_CABINETS.md
    std::vector<std::complex<double>> hear_cabinet(const CabinetBuild& build,
                                                   const CabinetMotion& motion,
                                                   const ComputedMicrophone& microphone);

    /// @brief Turns a spectrum at the solved frequencies into a response at K_COMPUTED_RATE.
    /// @param delay_s The delay of the first sound, which is smoothed over apart.
    std::vector<float> response_of(const std::vector<std::complex<double>>& spectrum,
                                   double delay_s);

    /// @brief Returns how far a microphone is from the middle of a speaker, in metres.
    double distance_to_speaker(const CabinetBuild& build, const ComputedMicrophone& microphone,
                               std::size_t speaker) noexcept;
} // namespace SushiDSP
