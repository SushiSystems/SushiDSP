/**************************************************************************/
/* jmc90_inverting_amplifier.cpp                                          */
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
 * @file jmc90_inverting_amplifier.cpp
 * @brief Implements the inverting op-amp stage as a netlist.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc90_inverting_amplifier.hpp"

#include <cstddef>

#include <SushiDSP/foundation/core/part_group.hpp>

namespace SushiDSP::Jmc90Parts
{
    namespace
    {
        /// @brief Lays out the stage around a virtual ground.
        LinearNetwork<2>::Netlist netlist_of(const InvertingAmplifierComponents& parts)
        {
            constexpr std::size_t K_SOURCE = 1, K_COUPLED = 2, K_INVERTING = 3, K_OUTPUT = 4;

            LinearNetwork<2>::Netlist netlist;
            netlist.node_count = K_OUTPUT;
            netlist.voltage_source(K_SOURCE, 0);
            netlist.capacitor(K_SOURCE, K_COUPLED, parts.coupling_farads);
            netlist.resistor(K_COUPLED, K_INVERTING, parts.input_ohms);
            netlist.nullor(0, K_INVERTING, K_OUTPUT, 0);
            netlist.potentiometer(K_INVERTING, K_OUTPUT, K_OUTPUT, parts.feedback_ohms);
            netlist.capacitor(K_INVERTING, K_OUTPUT, parts.feedback_farads);
            netlist.output(K_OUTPUT, 0);
            return netlist;
        }
    } // namespace

    InvertingAmplifierComponents fitted(PartBench& bench, const std::string& group,
                                        InvertingAmplifierComponents drawn)
    {
        const PartGroup fit(bench, group);
        drawn.coupling_farads =
            fit.capacitor("coupling_capacitor", "Coupling capacitor", drawn.coupling_farads);
        drawn.input_ohms = fit.resistor("input_resistor", "Input resistor", drawn.input_ohms);
        drawn.feedback_ohms = fit.pot("pot", "Pot", drawn.feedback_ohms);
        drawn.feedback_farads =
            fit.capacitor("feedback_capacitor", "Feedback capacitor", drawn.feedback_farads);
        return drawn;
    }

    InvertingAmplifier::InvertingAmplifier(double sample_rate,
                                           const InvertingAmplifierComponents& components)
        : network_(sample_rate, netlist_of(components))
    {
    }

    void InvertingAmplifier::set_position(double position)
    {
        network_.set_potentiometer(0, position);
        network_.update();
    }
} // namespace SushiDSP::Jmc90Parts
