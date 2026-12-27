/**************************************************************************/
/* power_parts.hpp                                                        */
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
 * @file power_parts.hpp
 * @brief Gives the tests one power amplifier whose gain follows from its numbers.
 * @author Mustafa Garip & Sushi Systems
 * @see tests/foundation/circuits/README.md
 */

#pragma once

#include <cstddef>

#include <SushiDSP/foundation/circuits/amplifier/power_amplifier.hpp>
#include <SushiDSP/foundation/circuits/stages/power_tube_presets.hpp>

namespace TestSupport
{
    /// @brief The tap's volts per volt at the inverter of power_parts().
    inline constexpr double K_POWER_FORWARD_GAIN = 20.0;

    /// @brief Returns equal pairs that share the output, a speaker of one impedance at every
    /// frequency, and two supplies of which the second stands at half the first.
    inline SushiDSP::PowerAmplifierComponents power_parts(std::size_t pairs)
    {
        const SushiDSP::PowerTubePreset tubes{33500.0f,
                                              220000.0f,
                                              -40.0f,
                                              6.0f,
                                              SushiDSP::K_PENTODE_EL34_GRID_CONDUCTION,
                                              SushiDSP::PlateSwing{35.0f, 250.0f}};
        SushiDSP::PowerAmplifierComponents parts{};
        parts.inverter = {300.0,  82.0e3, 100.0e3, 220.0e3, 470.0,
                          10.0e3, 1000.0, 1.0e6,   1000.0,  1.0e6};
        parts.tube_pairs.assign(pairs, {tubes, 1.0f / static_cast<float>(pairs),
                                        SushiDSP::PowerTubeKind::EL34, "Power tubes"});
        parts.transformer = {30.0f, 12000.0f, 0.3f};
        parts.supplies = {{0.0f, 0.05f, 1.0f}, {0.0f, 0.05f, 0.5f}};
        parts.speaker = {100.0, 1.0, 1.0, 1000.0, 1.0};
        parts.forward_gain = K_POWER_FORWARD_GAIN;
        return parts;
    }
} // namespace TestSupport
