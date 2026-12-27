/**************************************************************************/
/* mark2k_power.cpp                                                       */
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
 * @file mark2k_power.cpp
 * @brief Implements the Mark IIK's power amplifier from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark2k_power.hpp"

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

#include "mark2k_parameters.hpp"
#include "mark2k_supplies.hpp"

namespace SushiDSP::Mark2kParts
{
    namespace
    {
        /// @brief V6 and V7, the 6L6GC pair: the class AB1 point at 58 mA idle.
        constexpr PowerTubePreset K_INNER_PAIR{26642.4f,
                                               220000.0f,
                                               -45.0f,
                                               7.388139f,
                                               K_PENTODE_EL34_GRID_CONDUCTION,
                                               PlateSwing{81.2f, 311.2283f}};

        /// @brief V8 and V9, the triode-strapped EL34 pair behind 150 kOhm and over 560 kOhm.
        constexpr PowerTubePreset K_OUTER_PAIR{174442.4f,
                                               560000.0f,
                                               -45.0f,
                                               6.635772f,
                                               K_PENTODE_EL34_GRID_CONDUCTION,
                                               PlateSwing{132.2876f, 132.2876f}};

        /// @brief The tube halves the power switch leaves running: both pairs, or V8 and V9.
        constexpr std::uint32_t K_RUNNING_HALVES[] = {0b1111u, 0b1100u};

        /// @brief The corner the output tubes' grids and the wiring give the inverter's plates.
        constexpr double K_INVERTER_LOW_PASS_HZ = 30000.0;
    } // namespace

    PowerAmplifierComponents power_amplifier_parts()
    {
        PowerAmplifierComponents parts{};
        parts.inverter = {Supply::K_C, 82000.0, 91000.0,  168000.0, 470.0,
                          26400.0,     4000.0,  100000.0, 4000.0,   150000.0};
        parts.tube_pairs = {{K_INNER_PAIR, 0.6f, PowerTubeKind::Type6L6GC, "Inner pair"},
                            {K_OUTER_PAIR, 0.4f, PowerTubeKind::EL34, "Outer pair"}};
        parts.transformer = {60.0f, 8000.0f, 0.3f};
        parts.supplies = {{0.22f, 0.05f, 1.0f}, {0.12f, 0.05f, 1.0f}};
        parts.speaker = {100.0, 3.5, 1.6, 1500.0, 2.8};
        parts.forward_gain = 18.0;
        return parts;
    }

    PowerAmplifierSettings power_amplifier_settings(const PanelValues& panel)
    {
        const std::uint32_t power = panel.choice(Control::K_POWER);
        PowerAmplifierSettings settings;
        settings.feedback = {
            FirstOrderImpedance::bypassed(
                56000.0, 4.7e-9,
                3300.0 + 250000.0 * audio_taper_position(panel[Control::K_PRESENCE])),
            FirstOrderImpedance::bypassed(3300.0, 0.047e-6, 1500.0)};
        settings.inverter_low_pass_hz = K_INVERTER_LOW_PASS_HZ;
        settings.supply = power;
        settings.halves = K_RUNNING_HALVES[power];
        return settings;
    }
} // namespace SushiDSP::Mark2kParts
