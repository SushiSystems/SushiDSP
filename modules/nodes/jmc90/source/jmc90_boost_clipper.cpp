/**************************************************************************/
/* jmc90_boost_clipper.cpp                                                */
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
 * @file jmc90_boost_clipper.cpp
 * @brief Implements channel B's clipper from the factory's preamplifier drawing.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc90_boost_clipper.hpp"

#include <cstddef>

#include <SushiDSP/foundation/circuits/models/diode_kind.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

namespace SushiDSP::Jmc90Parts
{
    namespace
    {
        /// @brief Returns the bridge's two diodes and the one across it, in series each way.
        DiodeStringPort diodes(PartBench& bench)
        {
            const PartGroup fit(bench, "Boost clipper");
            return DiodeStringPort{
                diode_of(fit.choice("diodes", "Diodes", diode_names(), DiodeKind::Type1N4007)),
                3.0};
        }

        /// @brief Lays out the bridge behind 0.22 uF and 4.7 kOhm, the pre-equaliser and IC4b.
        DiodeClippedNetwork<5>::Netlist make_netlist(PartBench& bench)
        {
            const PartGroup fit(bench, "Boost clipper");
            constexpr std::size_t K_SOURCE = 1, K_COUPLED = 2, K_CLIPPED = 3, K_TREBLE = 4;
            constexpr std::size_t K_INPUT = 5, K_MIDDLE = 6, K_UPPER = 7, K_LOWER = 8;
            constexpr std::size_t K_INVERTING = 9, K_OUTPUT = 10;

            DiodeClippedNetwork<5>::Netlist netlist;
            netlist.node_count = K_OUTPUT;
            netlist.voltage_source(K_SOURCE, 0);
            netlist.capacitor(K_SOURCE, K_COUPLED,
                              fit.capacitor("coupling_capacitor", "Coupling capacitor", 0.22e-6));
            netlist.resistor(K_COUPLED, K_CLIPPED,
                             fit.resistor("input_resistor", "Input resistor", 4700.0));
            netlist.nonlinear(K_CLIPPED, 0);

            netlist.capacitor(K_CLIPPED, K_TREBLE,
                              fit.capacitor("treble_capacitor", "Treble capacitor", 4.7e-9));
            netlist.resistor(K_TREBLE, K_INPUT,
                             fit.resistor("treble_resistor", "Treble resistor", 10000.0));
            netlist.resistor(K_CLIPPED, K_MIDDLE,
                             fit.resistor("middle_resistor", "Middle resistor", 4700.0));
            netlist.capacitor(K_MIDDLE, K_UPPER,
                              fit.capacitor("middle_capacitor", "Middle capacitor", 0.22e-6));
            netlist.capacitor(K_MIDDLE, K_LOWER,
                              fit.capacitor("bass_capacitor", "Bass capacitor", 0.22e-6));
            netlist.resistor(
                K_INPUT, K_UPPER,
                fit.resistor("mix_resistor", "Resistor from the treble to the middle", 10000.0));
            netlist.resistor(K_UPPER, K_LOWER,
                             fit.resistor("bass_resistor", "Bass resistor", 100000.0));
            netlist.resistor(K_LOWER, 0,
                             fit.resistor("foot_resistor", "Resistor to ground", 4700.0));
            netlist.resistor(K_INPUT, 0, 100000.0);

            netlist.nullor(K_INPUT, K_INVERTING, K_OUTPUT, 0);
            netlist.resistor(K_OUTPUT, K_INVERTING,
                             fit.resistor("feedback_resistor", "Feedback resistor", 10000.0));
            netlist.capacitor(K_OUTPUT, K_INVERTING,
                              fit.capacitor("feedback_capacitor", "Feedback capacitor", 100.0e-12));
            netlist.resistor(K_INVERTING, 0,
                             fit.resistor("gain_resistor", "Resistor under the feedback", 22000.0));
            netlist.output(K_OUTPUT, 0);
            return netlist;
        }
    } // namespace

    BoostClipper::BoostClipper(AmplifierBench& bench)
        : network_(bench.sample_rate(), make_netlist(bench.parts()), diodes(bench.parts()))
    {
    }
} // namespace SushiDSP::Jmc90Parts
