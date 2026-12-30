/**************************************************************************/
/* open_loop_parts.hpp                                                    */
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
 * @file open_loop_parts.hpp
 * @brief Gives one open-loop power amplifier for the tests that need its parts.
 * @author Mustafa Garip & Sushi Systems
 * @see tests/foundation/circuits/README.md
 */

#pragma once

#include <optional>

#include <SushiDSP/foundation/circuits/amplifier/open_loop_power_amplifier.hpp>
#include <SushiDSP/foundation/circuits/stages/phase_inverter_presets.hpp>
#include <SushiDSP/foundation/circuits/stages/power_tube_presets.hpp>

namespace TestSupport
{
    /// @brief The transformer's level at both plates' full travel in open_loop_parts().
    inline constexpr float K_OPEN_LOOP_FULL_CLIP_UNITS = 2.0f;

    /// @brief Returns a matched EL34 pair on a supply that does not sag, without the pole of the
    /// inverter's grid.
    inline SushiDSP::OpenLoopPowerComponents open_loop_parts()
    {
        const SushiDSP::PowerTubePreset tubes{33500.0f,
                                              220000.0f,
                                              -40.0f,
                                              6.0f,
                                              SushiDSP::K_PENTODE_EL34_GRID_CONDUCTION,
                                              SushiDSP::PlateSwing{35.0f, 250.0f}};
        return {SushiDSP::drawn_inverter(SushiDSP::K_TRIODE12_AX7_INVERTER82K_PLATE, 10000.0f,
                                         1.0e6f),
                std::nullopt,
                tubes,
                SushiDSP::PowerTubeKind::EL34,
                0.0f,
                SushiDSP::transformer_units_per_plate_volt(tubes, K_OPEN_LOOP_FULL_CLIP_UNITS),
                {30.0f, 12000.0f, 0.3f},
                {0.0f, 0.05f, 1.0f}};
    }
} // namespace TestSupport
