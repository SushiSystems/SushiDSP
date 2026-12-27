/**************************************************************************/
/* mark5k_tone_network.cpp                                                */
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
 * @file mark5k_tone_network.cpp
 * @brief Implements the netlist all three Mark VK tone stacks are laid out on.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark5k_tone_network.hpp"

#include <SushiDSP/foundation/circuits/networks/absent_parts.hpp>
#include <SushiDSP/foundation/circuits/networks/series_impedance.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

namespace SushiDSP::Mark5kParts
{
    namespace
    {
        /// @brief Node indices of the network.
        struct Nodes
        {
                static constexpr std::size_t K_SOURCE = 1;      ///< The ideal plate voltage.
                static constexpr std::size_t K_PLATE = 2;       ///< Below the plate's resistance.
                static constexpr std::size_t K_INPUT = 3;       ///< The stack's input.
                static constexpr std::size_t K_SHELF = 4;       ///< Between the leg's two parts.
                static constexpr std::size_t K_TREBLE_TOP = 5;  ///< The treble pot's top.
                static constexpr std::size_t K_TREBLE = 6;      ///< The treble pot's wiper.
                static constexpr std::size_t K_TREBLE_FOOT = 7; ///< The treble pot's foot.
                static constexpr std::size_t K_SLOPE = 8;       ///< Past the slope resistor.
                static constexpr std::size_t K_BASS_TOP = 9;    ///< The bass rheostat's top.
                static constexpr std::size_t K_MIDDLE_TOP = 10; ///< The middle rheostat's top.
                static constexpr std::size_t K_OUTPUT_TOP = 11; ///< The output pot's top.
                static constexpr std::size_t K_WIPER = 12;      ///< The output pot's wiper.
                static constexpr std::size_t K_GRID = 13;       ///< The driven grid.
                static constexpr std::size_t K_CATHODE = 14;    ///< Between the source's two parts.
                static constexpr std::size_t K_COUNT = 14;      ///< Number of non-ground nodes.
        };

        /// @brief The pots' indices, in the order the netlist adds them.
        struct Pots
        {
                static constexpr std::size_t K_TREBLE = 0; ///< The treble pot.
                static constexpr std::size_t K_BASS = 1;   ///< The bass rheostat.
                static constexpr std::size_t K_MIDDLE = 2; ///< The middle rheostat.
                static constexpr std::size_t K_OUTPUT = 3; ///< The output pot.
        };

        /// @brief Lays out the network's netlist.
        LinearNetwork<10>::Netlist netlist_of(const ToneNetworkComponents& parts)
        {
            LinearNetwork<10>::Netlist netlist;
            netlist.node_count = Nodes::K_COUNT;
            netlist.voltage_source(Nodes::K_SOURCE, 0);
            place_series_impedance(netlist, Nodes::K_SOURCE, Nodes::K_CATHODE, Nodes::K_PLATE,
                                   parts.source);
            netlist.resistor(Nodes::K_PLATE, Nodes::K_INPUT, present_series_ohms(parts.input_ohms));
            netlist.capacitor(Nodes::K_PLATE, Nodes::K_INPUT, present_farads(parts.input_farads));
            netlist.resistor(Nodes::K_INPUT, Nodes::K_SHELF, present_shunt_ohms(parts.shelf_ohms));
            netlist.capacitor(Nodes::K_SHELF, 0, present_farads(parts.shelf_farads));

            netlist.capacitor(Nodes::K_INPUT, Nodes::K_TREBLE_TOP, parts.treble_farads);
            netlist.resistor(Nodes::K_INPUT, Nodes::K_SLOPE, parts.slope_ohms);
            netlist.capacitor(Nodes::K_SLOPE,
                              parts.bass_on_treble_foot ? Nodes::K_TREBLE_FOOT : Nodes::K_BASS_TOP,
                              parts.bass_farads);
            netlist.capacitor(Nodes::K_SLOPE, Nodes::K_MIDDLE_TOP, parts.middle_farads);
            netlist.potentiometer(Nodes::K_TREBLE_TOP, Nodes::K_TREBLE, Nodes::K_TREBLE_FOOT,
                                  parts.treble_pot_ohms);
            netlist.resistor(Nodes::K_TREBLE_FOOT, Nodes::K_BASS_TOP,
                             present_series_ohms(parts.foot_ohms));
            netlist.potentiometer(Nodes::K_BASS_TOP, Nodes::K_MIDDLE_TOP, Nodes::K_MIDDLE_TOP,
                                  parts.bass_pot_ohms);
            netlist.potentiometer(Nodes::K_MIDDLE_TOP, 0, 0, parts.middle_pot_ohms);

            netlist.resistor(Nodes::K_TREBLE, Nodes::K_OUTPUT_TOP,
                             present_series_ohms(parts.series_ohms));
            netlist.capacitor(Nodes::K_TREBLE_TOP, Nodes::K_OUTPUT_TOP,
                              present_farads(parts.bypass_farads));
            netlist.capacitor(Nodes::K_OUTPUT_TOP, 0, present_farads(parts.top_farads));
            netlist.potentiometer(Nodes::K_OUTPUT_TOP, Nodes::K_WIPER, 0, parts.output_pot_ohms);
            netlist.capacitor(Nodes::K_OUTPUT_TOP, Nodes::K_WIPER,
                              present_farads(parts.bright_farads));
            netlist.resistor(Nodes::K_WIPER, 0, present_shunt_ohms(parts.wiper_shunt_ohms));
            netlist.resistor(Nodes::K_WIPER, Nodes::K_GRID,
                             present_series_ohms(parts.stopper_ohms));
            netlist.capacitor(Nodes::K_GRID, 0, parts.grid_farads);
            netlist.output(Nodes::K_GRID, 0);
            return netlist;
        }
    } // namespace

    ToneNetworkComponents fitted(PartBench& bench, const std::string& group,
                                 ToneNetworkComponents drawn)
    {
        const PartGroup fit(bench, group);
        drawn.input_ohms =
            fit.resistor("input_resistor", "Resistor before the stack", drawn.input_ohms);
        drawn.input_farads =
            fit.capacitor("input_capacitor", "Capacitor across it", drawn.input_farads);
        drawn.shelf_ohms =
            fit.resistor("shelf_resistor", "Resistor at the stack's input", drawn.shelf_ohms);
        drawn.shelf_farads =
            fit.capacitor("shelf_capacitor", "Capacitor behind it", drawn.shelf_farads);
        drawn.treble_farads =
            fit.capacitor("treble_capacitor", "Treble capacitor", drawn.treble_farads);
        drawn.slope_ohms = fit.resistor("slope_resistor", "Slope resistor", drawn.slope_ohms);
        drawn.bass_farads = fit.capacitor("bass_capacitor", "Bass capacitor", drawn.bass_farads);
        drawn.middle_farads =
            fit.capacitor("middle_capacitor", "Middle capacitor", drawn.middle_farads);
        drawn.treble_pot_ohms = fit.pot("treble_pot", "Treble pot", drawn.treble_pot_ohms);
        drawn.foot_ohms =
            fit.resistor("treble_foot", "Resistor under the treble pot", drawn.foot_ohms);
        drawn.bass_pot_ohms = fit.pot("bass_pot", "Bass pot", drawn.bass_pot_ohms);
        drawn.middle_pot_ohms = fit.pot("middle_pot", "Middle pot", drawn.middle_pot_ohms);
        drawn.series_ohms = fit.resistor("series_resistor", "Series resistor", drawn.series_ohms);
        drawn.bypass_farads = fit.capacitor("bypass_capacitor", "Capacitor around the treble pot",
                                            drawn.bypass_farads);
        drawn.top_farads =
            fit.capacitor("shunt_capacitor", "Capacitor to ground", drawn.top_farads);
        drawn.output_pot_ohms = fit.pot("output_pot", "Gain pot", drawn.output_pot_ohms);
        drawn.bright_farads =
            fit.capacitor("bright_capacitor", "Bright capacitor", drawn.bright_farads);
        drawn.wiper_shunt_ohms =
            fit.resistor("wiper_resistor", "Resistor on the wiper", drawn.wiper_shunt_ohms);
        drawn.stopper_ohms = fit.resistor("grid_stopper", "Grid stopper", drawn.stopper_ohms);
        return drawn;
    }

    ToneNetwork::ToneNetwork(double sample_rate, const ToneNetworkComponents& components)
        : network_(sample_rate, netlist_of(components))
    {
    }

    void ToneNetwork::set_positions(const ToneStackPositions& positions)
    {
        network_.set_potentiometer(Pots::K_TREBLE, 1.0 - positions.treble);
        network_.set_potentiometer(Pots::K_BASS, positions.bass);
        network_.set_potentiometer(Pots::K_MIDDLE, positions.middle);
        network_.set_potentiometer(Pots::K_OUTPUT, 1.0 - positions.volume);
        network_.update();
    }
} // namespace SushiDSP::Mark5kParts
