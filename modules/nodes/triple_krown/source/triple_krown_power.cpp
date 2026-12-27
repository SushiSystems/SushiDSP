/**************************************************************************/
/* triple_krown_power.cpp                                                 */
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
 * @file triple_krown_power.cpp
 * @brief Implements the Triple Krown's power amplifier.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/triple_krown/README.md
 */

#include "triple_krown_power.hpp"

#include "triple_krown_supplies.hpp"

namespace SushiDSP::TripleKrownParts
{
    namespace
    {
        /// @brief Two EL34 a side at -38 V: 55 W a pair into 3.4 kOhm plate to plate, 30 mA idle.
        constexpr PowerTubePreset K_POWER_EL34{37000.0f,
                                               220000.0f,
                                               -38.0f,
                                               6.882361f,
                                               K_PENTODE_EL34_GRID_CONDUCTION,
                                               PlateSwing{25.5f, 280.2777f}};
    } // namespace

    PowerAmplifierComponents power_amplifier_parts()
    {
        PowerAmplifierComponents parts{};
        parts.inverter = {Supply::K_C, 82000.0,  91000.0,   220000.0, 475.0,
                          13200.0,     100000.0, 1000000.0, 3300.0,   1000000.0};
        parts.tube_pairs = {{K_POWER_EL34, 1.0f, PowerTubeKind::EL34, "Power tubes"}};
        parts.transformer = {60.0f, 8000.0f, 0.3f};
        parts.supplies = {{0.18f, 0.04f, 1.0f}};
        parts.speaker = {100.0, 3.5, 1.6, 1500.0, 2.8};
        parts.forward_gain = 20.0;
        return parts;
    }

    PowerAmplifierSettings power_amplifier_settings()
    {
        PowerAmplifierSettings settings;
        settings.feedback = {FirstOrderImpedance::resistor(47000.0),
                             FirstOrderImpedance::resistor(3300.0)};
        settings.inverter_low_pass_hz = 14000.0;
        return settings;
    }
} // namespace SushiDSP::TripleKrownParts
