/**************************************************************************/
/* jmc90_power.cpp                                                        */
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
 * @file jmc90_power.cpp
 * @brief Implements the JMC 90's power amplifier from the factory's drawing.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc90_power.hpp"

#include <cstdint>

#include "jmc90_parameters.hpp"

namespace SushiDSP::Jmc90Parts
{
    namespace
    {
        /// @brief Two 5881 a side at -50 V: 50 W a pair into 3.4 kOhm plate to plate, 35 mA idle.
        constexpr PowerTubePreset K_PENTODES{33500.0f,
                                             150000.0f,
                                             -50.0f,
                                             5.0f,
                                             K_PENTODE_EL34_GRID_CONDUCTION,
                                             PlateSwing{29.8f, 261.7f}};

        /// @brief The same tubes with their screens on their plates, at half the power.
        constexpr PowerTubePreset K_TRIODES{33500.0f,
                                            150000.0f,
                                            -50.0f,
                                            3.5f,
                                            K_PENTODE_EL34_GRID_CONDUCTION,
                                            PlateSwing{29.8f, 176.4f}};

        /// @brief The tube halves each position of the power select runs.
        constexpr std::uint32_t K_RUNNING_HALVES[] = {0b0011u, 0b1100u};

        /// @brief The inverter's supply, in volts.
        constexpr double K_INVERTER_SUPPLY_VOLTS = 400.0;

        /// @brief The corner of 100 pF across a plate and 100 pF between the plates.
        constexpr double K_INVERTER_LOW_PASS_HZ = 19000.0;

        /// @brief The tail's 4.7 kOhm foot with the 15 kOhm and the cathodes above it.
        constexpr double K_FEEDBACK_NODE_OHMS = 3600.0;
    } // namespace

    PowerAmplifierComponents power_amplifier_parts()
    {
        PowerAmplifierComponents parts{};
        parts.inverter = {K_INVERTER_SUPPLY_VOLTS,
                          82000.0,
                          100000.0,
                          150000.0,
                          1000.0,
                          19700.0,
                          1000.0,
                          1000000.0,
                          3600.0,
                          1000000.0};
        parts.tube_pairs = {{K_PENTODES, 1.0f, PowerTubeKind::Type6L6GC, "Power tubes"},
                            {K_TRIODES, 0.707f, PowerTubeKind::Type6L6GC, "Power tubes"}};
        parts.transformer = {60.0f, 8000.0f, 0.3f};
        parts.supplies = {{0.2f, 0.045f, 1.0f}};
        parts.speaker = {100.0, 3.5, 1.6, 1500.0, 2.8};
        parts.forward_gain = 16.0;
        return parts;
    }

    PowerAmplifierSettings power_amplifier_settings(const PanelValues& panel)
    {
        PowerAmplifierSettings settings;
        settings.feedback = {FirstOrderImpedance::bypassed(56000.0, 0.01e-6, 47000.0),
                             FirstOrderImpedance::shunted(K_FEEDBACK_NODE_OHMS, 0.022e-6, 4700.0)};
        settings.inverter_low_pass_hz = K_INVERTER_LOW_PASS_HZ;
        settings.halves = K_RUNNING_HALVES[panel.choice(Control::K_POWER)];
        return settings;
    }
} // namespace SushiDSP::Jmc90Parts
