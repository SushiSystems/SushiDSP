/**************************************************************************/
/* loaded_tone_stack.cpp                                                  */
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
 * @file loaded_tone_stack.cpp
 * @brief Implements the netlist of a tone stack, its volume pot and the grid behind it.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>

#include <SushiDSP/foundation/circuits/networks/absent_parts.hpp>
#include <SushiDSP/foundation/circuits/networks/series_impedance.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Node indices of the network.
        struct Nodes
        {
                static constexpr std::size_t K_SOURCE = 1;       ///< The ideal source.
                static constexpr std::size_t K_INPUT = 2;        ///< The stack's input.
                static constexpr std::size_t K_TREBLE_TOP = 3;   ///< The treble pot's top.
                static constexpr std::size_t K_TREBLE = 4;       ///< The treble pot's wiper.
                static constexpr std::size_t K_BASS_TOP = 5;     ///< The bass rheostat's top.
                static constexpr std::size_t K_SLOPE = 6;        ///< Past the slope resistor.
                static constexpr std::size_t K_MIDDLE_TOP = 7;   ///< The bass rheostat's foot.
                static constexpr std::size_t K_MIDDLE = 8;       ///< The middle pot's wiper.
                static constexpr std::size_t K_VOLUME_TOP = 9;   ///< The volume pot's top.
                static constexpr std::size_t K_VOLUME = 10;      ///< The volume pot's wiper.
                static constexpr std::size_t K_GRID = 11;        ///< The driven grid.
                static constexpr std::size_t K_TREBLE_FOOT = 12; ///< The treble pot's foot.
                static constexpr std::size_t K_LEG = 13;         ///< The wiper leg's capacitor top.
                static constexpr std::size_t K_LEG_POT = 14;     ///< The wiper leg's rheostat top.
                static constexpr std::size_t K_SOURCE_LEG = 15;  ///< Below the source's capacitor.
                static constexpr std::size_t K_CATHODE = 16; ///< Between the source's two parts.
                static constexpr std::size_t K_COUNT = 16;   ///< Number of non-ground nodes.
        };

        /// @brief The pots' indices, in the order the netlist adds them.
        struct Pots
        {
                static constexpr std::size_t K_TREBLE = 0; ///< The treble pot.
                static constexpr std::size_t K_BASS = 1;   ///< The bass rheostat.
                static constexpr std::size_t K_MIDDLE = 2; ///< The middle pot.
                static constexpr std::size_t K_VOLUME = 3; ///< The volume pot.
                static constexpr std::size_t K_LEG = 4;    ///< The wiper leg's rheostat.
        };

        /// @brief The resistance that holds an unused middle wiper to its track.
        constexpr double K_UNUSED_WIPER_OHMS = 1.0e9;

        /// @brief Lays out the network's netlist.
        LinearNetwork<8>::Netlist netlist_of(const LoadedToneStackComponents& components)
        {
            const bool wiper_fed = components.middle_feed == MiddleFeed::Wiper;

            LinearNetwork<8>::Netlist netlist;
            netlist.node_count = Nodes::K_COUNT;
            netlist.voltage_source(Nodes::K_SOURCE, 0);
            place_series_impedance(netlist, Nodes::K_SOURCE, Nodes::K_CATHODE, Nodes::K_INPUT,
                                   components.source);
            netlist.resistor(Nodes::K_INPUT, 0, present_shunt_ohms(components.source_shunt_ohms));

            netlist.capacitor(Nodes::K_INPUT, Nodes::K_SOURCE_LEG,
                              present_farads(components.source_shunt_farads));
            netlist.resistor(Nodes::K_SOURCE_LEG, 0,
                             present_series_ohms(components.source_shunt_series_ohms));
            netlist.capacitor(Nodes::K_INPUT, Nodes::K_TREBLE_TOP, components.treble_farads);
            netlist.resistor(Nodes::K_INPUT, Nodes::K_SLOPE, components.slope_ohms);
            netlist.capacitor(Nodes::K_SLOPE, Nodes::K_BASS_TOP, components.bass_farads);
            netlist.capacitor(Nodes::K_SLOPE, wiper_fed ? Nodes::K_MIDDLE : Nodes::K_MIDDLE_TOP,
                              components.middle_farads);

            netlist.potentiometer(Nodes::K_TREBLE_TOP, Nodes::K_TREBLE, Nodes::K_TREBLE_FOOT,
                                  components.treble_pot_ohms);
            netlist.resistor(Nodes::K_TREBLE_FOOT, Nodes::K_BASS_TOP,
                             present_series_ohms(components.treble_foot_ohms));
            netlist.potentiometer(Nodes::K_BASS_TOP, Nodes::K_MIDDLE_TOP, Nodes::K_MIDDLE_TOP,
                                  components.bass_pot_ohms);
            if (wiper_fed)
            {
                netlist.potentiometer(Nodes::K_MIDDLE_TOP, Nodes::K_MIDDLE, 0,
                                      components.middle_pot_ohms);
            }
            else
            {
                netlist.potentiometer(Nodes::K_MIDDLE_TOP, 0, 0, components.middle_pot_ohms);
                netlist.resistor(Nodes::K_MIDDLE_TOP, Nodes::K_MIDDLE, K_UNUSED_WIPER_OHMS);
            }
            netlist.resistor(Nodes::K_MIDDLE_TOP, 0,
                             present_shunt_ohms(components.middle_shunt_ohms));

            netlist.resistor(Nodes::K_TREBLE, Nodes::K_VOLUME_TOP,
                             present_series_ohms(components.series_ohms));
            netlist.potentiometer(Nodes::K_VOLUME_TOP, Nodes::K_VOLUME, 0,
                                  components.volume_pot_ohms);
            netlist.capacitor(Nodes::K_VOLUME_TOP, Nodes::K_VOLUME,
                              present_farads(components.bright_farads));
            netlist.resistor(Nodes::K_VOLUME_TOP, 0,
                             present_shunt_ohms(components.volume_shunt_ohms));

            netlist.resistor(Nodes::K_TREBLE, Nodes::K_LEG,
                             present_series_ohms(components.wiper_shunt_ohms));
            netlist.capacitor(Nodes::K_LEG, Nodes::K_LEG_POT,
                              present_farads(components.wiper_shunt_farads));
            netlist.potentiometer(Nodes::K_LEG_POT, 0, 0,
                                  present_series_ohms(components.wiper_shunt_pot_ohms));
            netlist.resistor(Nodes::K_VOLUME, Nodes::K_GRID,
                             present_series_ohms(components.stopper_ohms));
            netlist.resistor(Nodes::K_GRID, 0, present_shunt_ohms(components.grid_leak_ohms));
            netlist.capacitor(Nodes::K_GRID, 0, components.grid_farads);
            netlist.output(Nodes::K_GRID, 0);
            return netlist;
        }
    } // namespace

    LoadedToneStack::LoadedToneStack(double sample_rate,
                                     const LoadedToneStackComponents& components)
        : middle_feed_(components.middle_feed), network_(sample_rate, netlist_of(components))
    {
    }

    void LoadedToneStack::set_positions(const ToneStackPositions& positions)
    {
        network_.set_potentiometer(Pots::K_TREBLE, 1.0 - positions.treble);
        network_.set_potentiometer(Pots::K_BASS, positions.bass);
        // A wiper-fed pot turns toward its top; a rheostat grows from its top.
        network_.set_potentiometer(Pots::K_MIDDLE, middle_feed_ == MiddleFeed::Wiper
                                                       ? 1.0 - positions.middle
                                                       : positions.middle);
        network_.set_potentiometer(Pots::K_VOLUME, 1.0 - positions.volume);
        network_.set_potentiometer(Pots::K_LEG, positions.wiper_shunt);
        network_.update();
    }
} // namespace SushiDSP
