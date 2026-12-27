/**************************************************************************/
/* jmc90_normal_clipper.cpp                                               */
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
 * @file jmc90_normal_clipper.cpp
 * @brief Implements IC4a from the factory's preamplifier drawing.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc90_normal_clipper.hpp"

#include <cstddef>

#include <SushiDSP/foundation/circuits/models/diode_kind.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

namespace SushiDSP::Jmc90Parts
{
    namespace
    {
        /// @brief Returns the two red LEDs in series each way.
        DiodeStringPort diodes(PartBench& bench)
        {
            const PartGroup fit(bench, "Normal clipper");
            return DiodeStringPort{
                diode_of(fit.choice("diodes", "Diodes", diode_names(), DiodeKind::RedLed)), 2.0};
        }

        /// @brief Lays out C25, R56, R54, VR1 with C34 and C33, and the LEDs around IC4a.
        DiodeClippedNetwork<3>::Netlist make_netlist(PartBench& bench)
        {
            const PartGroup fit(bench, "Normal clipper");
            constexpr std::size_t K_SOURCE = 1, K_COUPLED = 2, K_TRACK = 3, K_INVERTING = 4;
            constexpr std::size_t K_OUTPUT = 5;

            DiodeClippedNetwork<3>::Netlist netlist;
            netlist.node_count = K_OUTPUT;
            netlist.voltage_source(K_SOURCE, 0);
            netlist.capacitor(K_SOURCE, K_COUPLED,
                              fit.capacitor("coupling_capacitor", "Coupling capacitor", 0.047e-6));
            netlist.resistor(K_COUPLED, 0,
                             fit.resistor("load_resistor", "Resistor behind it", 22000.0));
            netlist.resistor(K_COUPLED, K_TRACK,
                             fit.resistor("input_resistor", "Input resistor", 12000.0));
            netlist.potentiometer(K_TRACK, K_INVERTING, K_OUTPUT,
                                  fit.pot("pot", "Preamp volume pot", 220000.0));
            netlist.capacitor(K_TRACK, K_INVERTING,
                              fit.capacitor("treble_capacitor", "Treble capacitor", 1.0e-9));
            netlist.capacitor(K_INVERTING, K_OUTPUT,
                              fit.capacitor("feedback_capacitor", "Feedback capacitor", 47.0e-12));
            netlist.nullor(0, K_INVERTING, K_OUTPUT, 0);
            netlist.nonlinear(K_INVERTING, K_OUTPUT);
            netlist.output(K_OUTPUT, 0);
            return netlist;
        }
    } // namespace

    NormalClipper::NormalClipper(AmplifierBench& bench)
        : network_(bench.sample_rate(), make_netlist(bench.parts()), diodes(bench.parts()))
    {
    }

    void NormalClipper::set_position(double position)
    {
        network_.set_potentiometer(0, 1.0 - position);
        network_.update();
    }
} // namespace SushiDSP::Jmc90Parts
