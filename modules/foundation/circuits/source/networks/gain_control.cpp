/**************************************************************************/
/* gain_control.cpp                                                       */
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
 * @file gain_control.cpp
 * @brief Implements the netlist around a gain potentiometer.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/networks/gain_control.hpp>

#include <SushiDSP/foundation/circuits/networks/absent_parts.hpp>
#include <SushiDSP/foundation/circuits/networks/series_impedance.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Node indices of the network.
        struct Nodes
        {
                static constexpr std::size_t K_SOURCE = 1;  ///< The ideal plate voltage.
                static constexpr std::size_t K_PLATE = 2;   ///< Below the plate's resistance.
                static constexpr std::size_t K_COUPLED = 3; ///< Past the coupling capacitor.
                static constexpr std::size_t K_TOP = 4;     ///< The pot's top end.
                static constexpr std::size_t K_WIPER = 5;   ///< The pot's wiper.
                static constexpr std::size_t K_GRID = 6;    ///< The driven grid.
                static constexpr std::size_t K_CATHODE = 7; ///< Between the source's two parts.
                static constexpr std::size_t K_COUNT = 7;   ///< Number of non-ground nodes.
        };

        /// @brief The one pot's index in the netlist.
        constexpr std::size_t K_GAIN_POT = 0;

        /// @brief Lays out the network's netlist.
        LinearNetwork<5>::Netlist netlist_of(const GainControlComponents& components)
        {
            LinearNetwork<5>::Netlist netlist;
            netlist.node_count = Nodes::K_COUNT;
            netlist.voltage_source(Nodes::K_SOURCE, 0);
            place_series_impedance(netlist, Nodes::K_SOURCE, Nodes::K_CATHODE, Nodes::K_PLATE,
                                   components.source);
            netlist.capacitor(Nodes::K_PLATE, Nodes::K_COUPLED, components.coupling_farads);
            netlist.resistor(Nodes::K_COUPLED, 0,
                             present_shunt_ohms(components.coupled_shunt_ohms));
            netlist.resistor(Nodes::K_COUPLED, Nodes::K_TOP,
                             present_series_ohms(components.series_ohms));
            netlist.capacitor(Nodes::K_COUPLED, Nodes::K_TOP,
                              present_farads(components.series_farads));
            netlist.resistor(Nodes::K_TOP, 0, present_shunt_ohms(components.track_shunt_ohms));
            netlist.potentiometer(Nodes::K_TOP, Nodes::K_WIPER, 0, components.potentiometer_ohms);
            netlist.capacitor(Nodes::K_TOP, Nodes::K_WIPER,
                              present_farads(components.bright_farads));
            netlist.resistor(Nodes::K_TOP, Nodes::K_WIPER,
                             present_shunt_ohms(components.bright_shunt_ohms));
            netlist.resistor(Nodes::K_WIPER, Nodes::K_GRID,
                             present_series_ohms(components.stopper_ohms));
            netlist.resistor(Nodes::K_GRID, 0, present_shunt_ohms(components.grid_leak_ohms));
            netlist.capacitor(Nodes::K_GRID, 0, components.grid_farads);
            netlist.output(Nodes::K_GRID, 0);
            return netlist;
        }
    } // namespace

    GainControl::GainControl(double sample_rate, const GainControlComponents& components)
        : network_(sample_rate, netlist_of(components))
    {
    }

    void GainControl::set_position(double position)
    {
        network_.set_potentiometer(K_GAIN_POT, 1.0 - position);
        network_.update();
    }
} // namespace SushiDSP
