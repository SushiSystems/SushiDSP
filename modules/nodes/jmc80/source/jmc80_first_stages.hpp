/**************************************************************************/
/* jmc80_first_stages.hpp                                                 */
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
 * @file jmc80_first_stages.hpp
 * @brief Defines what the JMC 80's two inputs share: V1a's and V1b's gains and grid resistances.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/jmc80/README.md
 */

#pragma once

#include <SushiDSP/foundation/circuits/amplifier/drawn_triode.hpp>
#include <SushiDSP/foundation/circuits/stages/miller_input_capacitance.hpp>

namespace SushiDSP::Jmc80Parts
{
    // Component values are approximations, not measured; see modules/nodes/jmc80/README.md.
    inline constexpr float K_TRIODE_SOURCE_RESISTANCE = 10000.0f;
    inline constexpr float K_TRIODE_GRID_LEAK = 1000000.0f;

    // One 100 kOhm plate load drives all three grids; see modules/nodes/jmc80/README.md.
    inline constexpr float K_PLATE_LOAD_OHMS = 100000.0f;

    /// @brief V1b's gain with its 10 kOhm cathode unbypassed, mu*Ra/(ra + Ra + (mu + 1)*Rk) at
    /// its idle point: gm 0.6812 mA/V, ra 115.768 kOhm, mu 78.8604; jmc_v1b_cold's AC sweep
    /// reads +16.89 dB (the grid knee antialiasing design spec in the version history
    /// section 6).
    inline constexpr float K_V1B_GAIN = 7.774305f;

    /// @brief The preamplifier's supply, in volts.
    inline constexpr double K_SUPPLY_VOLTS = 360.0;

    /// @brief V1b, the cold clipper: 100 kOhm over a bare 10 kOhm carrying 0.340132 mA, the plate
    /// at 325.986790 V and 121.553151 V at Vgk = 0 (jmc_v1b_cold).
    inline constexpr DrawnTriode K_V1B{{K_SUPPLY_VOLTS, K_PLATE_LOAD_OHMS, 10000.0, 0.0},
                                       0.0,
                                       false,
                                       K_TRIODE_SOURCE_RESISTANCE,
                                       K_TRIODE_GRID_LEAK,
                                       -3.401321f,
                                       K_V1B_GAIN,
                                       PlateSwing{34.013210f, 204.433638f}};

    /// @brief Returns the corner a triode's input capacitance makes behind a 100 kOhm plate load.
    inline double miller_corner_hz(const DrawnTriode& driven)
    {
        return miller_capacitance_of(driven.circuit.tube).corner_hz(driven.gain, K_PLATE_LOAD_OHMS);
    }
} // namespace SushiDSP::Jmc80Parts
