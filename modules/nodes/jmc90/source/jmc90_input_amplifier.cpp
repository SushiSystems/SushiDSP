/**************************************************************************/
/* jmc90_input_amplifier.cpp                                              */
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
 * @file jmc90_input_amplifier.cpp
 * @brief Implements IC1 from the factory's preamplifier drawing.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc90_input_amplifier.hpp"

#include <cstddef>

#include <SushiDSP/foundation/core/part_group.hpp>

namespace SushiDSP::Jmc90Parts
{
    namespace
    {
        /// @brief Lays out R35, C23, C5 and R6 with one half of IC1.
        LinearNetwork<4>::Netlist netlist_of(const InputAmplifierComponents& parts)
        {
            constexpr std::size_t K_SOURCE = 1, K_FILTERED = 2, K_INPUT = 3, K_INVERTING = 4;
            constexpr std::size_t K_OUTPUT = 5, K_GROUND_LEG = 6;

            LinearNetwork<4>::Netlist netlist;
            netlist.node_count = K_GROUND_LEG;
            netlist.voltage_source(K_SOURCE, 0);
            netlist.resistor(K_SOURCE, K_FILTERED, 10000.0);
            netlist.capacitor(K_FILTERED, 0, 100.0e-12);
            netlist.capacitor(K_FILTERED, K_INPUT, parts.coupling_farads);
            netlist.resistor(K_INPUT, 0, 1000000.0);
            netlist.nullor(K_INPUT, K_INVERTING, K_OUTPUT, 0);
            netlist.resistor(K_OUTPUT, K_INVERTING, parts.feedback_ohms);
            netlist.capacitor(K_OUTPUT, K_INVERTING, parts.feedback_farads);
            netlist.resistor(K_INVERTING, K_GROUND_LEG, parts.ground_ohms);
            netlist.capacitor(K_GROUND_LEG, 0, parts.ground_farads);
            netlist.output(K_OUTPUT, 0);
            return netlist;
        }
    } // namespace

    InputAmplifierComponents fitted(PartBench& bench, const std::string& group,
                                    InputAmplifierComponents drawn)
    {
        const PartGroup fit(bench, group);
        drawn.coupling_farads =
            fit.capacitor("coupling_capacitor", "Coupling capacitor", drawn.coupling_farads);
        drawn.ground_ohms =
            fit.resistor("ground_resistor", "Resistor to ground", drawn.ground_ohms);
        drawn.ground_farads =
            fit.capacitor("ground_capacitor", "Capacitor to ground", drawn.ground_farads);
        drawn.feedback_ohms =
            fit.resistor("feedback_resistor", "Feedback resistor", drawn.feedback_ohms);
        drawn.feedback_farads =
            fit.capacitor("feedback_capacitor", "Feedback capacitor", drawn.feedback_farads);
        return drawn;
    }

    InputAmplifier::InputAmplifier(double sample_rate, const InputAmplifierComponents& components)
        : network_(sample_rate, netlist_of(components))
    {
    }
} // namespace SushiDSP::Jmc90Parts
