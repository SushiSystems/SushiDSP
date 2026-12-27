/**************************************************************************/
/* hv4_supplies.hpp                                                       */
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
 * @file hv4_supplies.hpp
 * @brief Defines what the HV-4's four channels hang from: the supply and V1a's plate.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/hv4/README.md
 */

#pragma once

#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

namespace SushiDSP::Hv4Parts
{
    /// @brief The preamplifier's supply, in volts.
    inline constexpr double K_SUPPLY_VOLTS = 367.0;

    /// @brief What every channel passes from its coupling capacitor to R26.
    /// @see modules/nodes/hv4/README.md, "The level ahead of V3a"
    inline constexpr float K_RELAY_NODE_DIVIDER = 0.4996003f;

    /// @brief The knob movement below which a channel leaves its coefficients alone.
    inline constexpr float K_COEFFICIENT_EPSILON = 1e-4f;

    /// @brief Returns the parts of a 120 kOhm stage whose cathode carries 1 uF.
    constexpr BiasedTriodeComponents stage_parts(double cathode_ohms, double source_ohms,
                                                 double plate_load_ohms)
    {
        return {{K_SUPPLY_VOLTS, 120000.0, cathode_ohms, 0.0},
                {1.0e-6, 0.0},
                source_ohms,
                plate_load_ohms};
    }
} // namespace SushiDSP::Hv4Parts
