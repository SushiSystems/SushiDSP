/**************************************************************************/
/* coupled_divider.cpp                                                    */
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
 * @file coupled_divider.cpp
 * @brief Implements the netlist between one plate and the next grid.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>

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
                static constexpr std::size_t K_DIVIDED = 4; ///< The divider's output.
                static constexpr std::size_t K_GRID = 5;    ///< The driven grid.
                static constexpr std::size_t K_CATHODE = 6; ///< Between the source's two parts.
                static constexpr std::size_t K_COUNT = 6;   ///< Number of non-ground nodes.
        };

        /// @brief Lays out the network's netlist.
        LinearNetwork<6>::Netlist netlist_of(const CoupledDividerComponents& components)
        {
            LinearNetwork<6>::Netlist netlist;
            netlist.node_count = Nodes::K_COUNT;
            netlist.voltage_source(Nodes::K_SOURCE, 0);
            place_series_impedance(netlist, Nodes::K_SOURCE, Nodes::K_CATHODE, Nodes::K_PLATE,
                                   components.source);
            netlist.capacitor(Nodes::K_PLATE, 0, present_farads(components.source_farads));
            netlist.capacitor(Nodes::K_PLATE, Nodes::K_COUPLED, components.coupling_farads);
            netlist.resistor(Nodes::K_COUPLED, 0,
                             present_shunt_ohms(components.coupled_shunt_ohms));
            netlist.resistor(Nodes::K_COUPLED, Nodes::K_DIVIDED,
                             present_series_ohms(components.series_ohms));
            netlist.capacitor(Nodes::K_COUPLED, Nodes::K_DIVIDED,
                              present_farads(components.series_farads));
            netlist.resistor(Nodes::K_DIVIDED, 0, present_shunt_ohms(components.shunt_ohms));
            netlist.capacitor(Nodes::K_DIVIDED, 0, present_farads(components.shunt_farads));
            netlist.resistor(Nodes::K_DIVIDED, Nodes::K_GRID,
                             present_series_ohms(components.stopper_ohms));
            netlist.resistor(Nodes::K_GRID, 0, present_shunt_ohms(components.grid_leak_ohms));
            netlist.capacitor(Nodes::K_GRID, 0, components.grid_farads);
            netlist.output(Nodes::K_GRID, 0);
            return netlist;
        }
    } // namespace

    CoupledDivider::CoupledDivider(double sample_rate, const CoupledDividerComponents& components)
        : network_(sample_rate, netlist_of(components))
    {
    }
} // namespace SushiDSP
