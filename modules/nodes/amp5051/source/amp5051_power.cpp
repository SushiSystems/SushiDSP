/**************************************************************************/
/* amp5051_power.cpp                                                      */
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
 * @file amp5051_power.cpp
 * @brief Implements the 5051's power amplifier from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "amp5051_power.hpp"

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

#include "amp5051_parameters.hpp"
#include "amp5051_supplies.hpp"

namespace SushiDSP::Amp5051Parts
{
    namespace
    {
        /// @brief Two 6L6GC a side at -55 V, the class AB1 point of 55 W into 5600 ohms doubled,
        /// at 30 mA idle.
        constexpr PowerTubePreset K_POWER_6L6_GC{39000.0f,
                                                 220000.0f,
                                                 -55.0f,
                                                 5.995340f,
                                                 K_PENTODE_EL34_GRID_CONDUCTION,
                                                 PlateSwing{42.0f, 350.4283f}};

        /// @brief The corner of 100 pF and the output tubes' grids on the inverter's plates.
        constexpr double K_INVERTER_LOW_PASS_HZ = 25000.0;

        /// @brief The resonance rheostat, its 6.8 nF and the 39 kOhm from the speaker tap.
        constexpr double K_RESONANCE_POT_OHMS = 1000000.0, K_RESONANCE_FARADS = 6.8e-9;
        constexpr double K_FEEDBACK_OHMS = 39000.0;

        /// @brief The tail's 4.7 kOhm foot with the 10 kOhm and the cathodes above it.
        constexpr double K_FEEDBACK_NODE_OHMS = 3300.0;

        /// @brief The presence rheostat and the 0.1 uF and 33 nF in series with it.
        constexpr double K_PRESENCE_POT_OHMS = 10000.0, K_PRESENCE_FARADS = 0.133e-6;
    } // namespace

    PowerAmplifierComponents power_amplifier_parts()
    {
        PowerAmplifierComponents parts{};
        parts.inverter = {K_SUPPLY_VOLTS, 82000.0,  100000.0,  220000.0, 470.0,
                          14700.0,        145000.0, 1000000.0, 3300.0,   1000000.0};
        parts.tube_pairs = {{K_POWER_6L6_GC, 1.0f, PowerTubeKind::Type6L6GC, "Power tubes"}};
        parts.transformer = {60.0f, 8000.0f, 0.3f};
        parts.supplies = {{0.2f, 0.045f, 1.0f}};
        parts.speaker = {100.0, 3.5, 1.6, 1500.0, 2.8};
        parts.forward_gain = 20.0;
        return parts;
    }

    PowerAmplifierSettings power_amplifier_settings(const PanelValues& panel)
    {
        const double resonance = audio_taper_position(panel[Control::K_RESONANCE]);
        const double presence = audio_taper_position(1.0f - panel[Control::K_PRESENCE]);
        PowerAmplifierSettings settings;
        settings.feedback = {FirstOrderImpedance::bypassed(resonance * K_RESONANCE_POT_OHMS,
                                                           K_RESONANCE_FARADS, K_FEEDBACK_OHMS),
                             FirstOrderImpedance::shunted(K_FEEDBACK_NODE_OHMS, K_PRESENCE_FARADS,
                                                          presence * K_PRESENCE_POT_OHMS)};
        settings.inverter_low_pass_hz = K_INVERTER_LOW_PASS_HZ;
        return settings;
    }
} // namespace SushiDSP::Amp5051Parts
