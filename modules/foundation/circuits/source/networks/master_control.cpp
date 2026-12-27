/**************************************************************************/
/* master_control.cpp                                                     */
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
 * @file master_control.cpp
 * @brief Implements the netlist around a master volume.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/networks/master_control.hpp>

#include <SushiDSP/foundation/circuits/networks/absent_parts.hpp>
#include <SushiDSP/foundation/circuits/networks/series_impedance.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Lays out the network's netlist.
        LinearNetwork<4>::Netlist netlist_of(const MasterControlComponents& parts)
        {
            constexpr std::size_t K_SOURCE = 1, K_PLATE = 2, K_COUPLED = 3, K_TOP = 4;
            constexpr std::size_t K_LEG = 5, K_WIPER = 6, K_LOAD = 7, K_LEG_POT = 8, K_CATHODE = 9;

            LinearNetwork<4>::Netlist netlist;
            netlist.node_count = K_CATHODE;
            netlist.voltage_source(K_SOURCE, 0);
            place_series_impedance(netlist, K_SOURCE, K_CATHODE, K_PLATE, parts.source);
            netlist.capacitor(K_PLATE, K_COUPLED, parts.coupling_farads);
            netlist.resistor(K_COUPLED, K_TOP, present_series_ohms(parts.series_ohms));
            netlist.capacitor(K_TOP, K_LEG, present_farads(parts.leg_farads));
            netlist.resistor(K_LEG, K_LEG_POT, present_series_ohms(parts.leg_ohms));
            if (parts.wiring == MasterWiring::Divider)
            {
                netlist.potentiometer(K_TOP, K_WIPER, 0, parts.pot_ohms);
            }
            else
            {
                netlist.potentiometer(K_TOP, 0, 0, parts.pot_ohms);
                netlist.resistor(K_TOP, K_WIPER, present_series_ohms(0.0));
            }
            netlist.potentiometer(K_LEG_POT, 0, 0, present_series_ohms(parts.leg_pot_ohms));
            netlist.resistor(K_WIPER, K_LOAD, present_series_ohms(parts.load_series_ohms));
            netlist.resistor(K_LOAD, 0, parts.load_ohms);
            netlist.capacitor(K_LOAD, 0, parts.load_farads);
            netlist.output(K_LOAD, 0);
            return netlist;
        }
    } // namespace

    MasterControl::MasterControl(double sample_rate, const MasterControlComponents& components)
        : wiring_(components.wiring), network_(sample_rate, netlist_of(components))
    {
    }

    void MasterControl::set_position(double position, double leg_position)
    {
        network_.set_potentiometer(0, wiring_ == MasterWiring::Divider ? 1.0 - position : position);
        network_.set_potentiometer(1, leg_position);
        network_.update();
    }
} // namespace SushiDSP
