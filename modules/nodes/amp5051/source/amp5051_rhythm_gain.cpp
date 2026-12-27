/**************************************************************************/
/* amp5051_rhythm_gain.cpp                                                */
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
 * @file amp5051_rhythm_gain.cpp
 * @brief Implements the rhythm channel's gain network from the factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "amp5051_rhythm_gain.hpp"

#include <SushiDSP/foundation/circuits/networks/absent_parts.hpp>
#include <SushiDSP/foundation/circuits/networks/series_impedance.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

namespace SushiDSP::Amp5051Parts
{
    namespace
    {
        /// @brief Node indices of the network.
        struct Nodes
        {
                static constexpr std::size_t K_SOURCE = 1;   ///< The ideal plate voltage.
                static constexpr std::size_t K_PLATE = 2;    ///< Below the plate's resistance.
                static constexpr std::size_t K_COUPLED = 3;  ///< Past the coupling capacitor.
                static constexpr std::size_t K_RELAY = 4;    ///< Past the Crunch relay's parts.
                static constexpr std::size_t K_BRIGHT = 5;   ///< Between 470 pF and 2.2 MOhm.
                static constexpr std::size_t K_TOP = 6;      ///< The pot's top.
                static constexpr std::size_t K_LEG = 7;      ///< Below the clean leg's 39 kOhm.
                static constexpr std::size_t K_WIPER = 8;    ///< The pot's wiper.
                static constexpr std::size_t K_GRID = 9;     ///< V1B's grid.
                static constexpr std::size_t K_CATHODE = 10; ///< Between the source's two parts.
                static constexpr std::size_t K_COUNT = 10;   ///< Number of non-ground nodes.
        };

        /// @brief The lead channel's network, which stays on the coupling capacitor.
        constexpr double K_IDLE_LEAD_OHMS = 970000.0;

        /// @brief Lays out the network's netlist.
        LinearNetwork<7>::Netlist netlist_of(PartBench& bench, const RhythmSwitches& switches,
                                             const FirstOrderImpedance& source, double grid_farads)
        {
            const PartGroup fit(bench, "Rhythm gain");
            LinearNetwork<7>::Netlist netlist;
            netlist.node_count = Nodes::K_COUNT;
            netlist.voltage_source(Nodes::K_SOURCE, 0);
            place_series_impedance(netlist, Nodes::K_SOURCE, Nodes::K_CATHODE, Nodes::K_PLATE,
                                   source);
            netlist.capacitor(Nodes::K_PLATE, Nodes::K_COUPLED,
                              fit.capacitor("coupling_capacitor", "Coupling capacitor", 0.022e-6));
            netlist.resistor(Nodes::K_COUPLED, 0, K_IDLE_LEAD_OHMS);

            netlist.resistor(Nodes::K_COUPLED, Nodes::K_RELAY,
                             fit.resistor("series_resistor", "Series resistor",
                                          switches.crunch ? 2200.0 : 470000.0));
            netlist.capacitor(Nodes::K_COUPLED, Nodes::K_RELAY,
                              fit.capacitor("treble_capacitor", "Treble capacitor",
                                            switches.crunch ? 470.0e-12 : 270.0e-12));
            netlist.resistor(Nodes::K_RELAY, Nodes::K_TOP,
                             fit.resistor("pot_resistor", "Resistor before the pot", 1000000.0));
            netlist.capacitor(
                Nodes::K_RELAY, Nodes::K_BRIGHT,
                fit.capacitor("bright_capacitor", "Bright switch's capacitor", 470.0e-12));
            netlist.resistor(
                Nodes::K_BRIGHT, Nodes::K_TOP,
                present_series_ohms(fit.resistor("bright_resistor", "Bright switch's resistor",
                                                 switches.bright ? 0.0 : 2200000.0)));
            netlist.resistor(
                Nodes::K_TOP, Nodes::K_LEG,
                present_shunt_ohms(fit.resistor("clean_resistor", "Clean leg's resistor",
                                                switches.crunch ? 0.0 : 39000.0)));
            netlist.capacitor(Nodes::K_LEG, 0,
                              fit.capacitor("clean_capacitor", "Clean leg's capacitor", 0.1e-6));

            netlist.potentiometer(Nodes::K_TOP, Nodes::K_WIPER, 0,
                                  fit.pot("pot", "Pot", 1000000.0));
            netlist.capacitor(
                Nodes::K_TOP, Nodes::K_WIPER,
                fit.capacitor("wiper_capacitor", "Capacitor across the pot", 180.0e-12));
            netlist.resistor(Nodes::K_WIPER, Nodes::K_GRID,
                             fit.resistor("grid_stopper", "Grid stopper", 470000.0));
            netlist.capacitor(Nodes::K_GRID, 0, grid_farads);
            netlist.output(Nodes::K_GRID, 0);
            return netlist;
        }
    } // namespace

    RhythmGain::RhythmGain(AmplifierBench& bench, const RhythmSwitches& switches,
                           const FirstOrderImpedance& source, double grid_farads)
        : network_(bench.sample_rate(), netlist_of(bench.parts(), switches, source, grid_farads))
    {
    }

    void RhythmGain::set_position(double position)
    {
        network_.set_potentiometer(0, 1.0 - position);
        network_.update();
    }
} // namespace SushiDSP::Amp5051Parts
