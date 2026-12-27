/**************************************************************************/
/* hv4_first_channel.cpp                                                  */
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
 * @file hv4_first_channel.cpp
 * @brief Implements the HV-4's first channel from its preamplifier schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "hv4_first_channel.hpp"

#include <SushiDSP/foundation/circuits/networks/absent_parts.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

#include "hv4_parameters.hpp"
#include "hv4_supplies.hpp"

namespace SushiDSP::Hv4Parts
{
    namespace
    {
        /// @brief Returns C3, the three 470 kOhm sections, the bright leg and the gain rheostat.
        LinearNetwork<6>::Netlist gain_netlist(PartBench& bench, bool bright)
        {
            constexpr std::size_t K_SOURCE = 1, K_PLATE = 2, K_COUPLED = 3, K_FIRST = 4;
            constexpr std::size_t K_SECOND = 5, K_TOP = 6, K_BRIGHT = 7, K_GRID = 8;

            const PartGroup fit(bench, "Channel 1 gain");
            const GridStage v3a = fitted_v3a(bench);
            LinearNetwork<6>::Netlist netlist;
            netlist.node_count = K_GRID;
            netlist.voltage_source(K_SOURCE, 0);
            netlist.resistor(K_SOURCE, K_PLATE, fitted_v1a_plate(bench).impedance_ohms);
            netlist.capacitor(K_PLATE, K_COUPLED,
                              fit.capacitor("coupling_capacitor", "Coupling capacitor", 0.22e-6));
            netlist.resistor(K_COUPLED, K_FIRST,
                             fit.resistor("first_resistor", "First series resistor", 470000.0));
            netlist.capacitor(K_COUPLED, K_FIRST,
                              fit.capacitor("first_capacitor", "First treble capacitor", 2.2e-9));
            netlist.resistor(K_FIRST, 0,
                             fit.resistor("shunt_resistor", "Resistor to ground", 220000.0));
            netlist.resistor(K_FIRST, K_SECOND,
                             fit.resistor("second_resistor", "Second series resistor", 470000.0));
            netlist.capacitor(
                K_FIRST, K_SECOND,
                fit.capacitor("second_capacitor", "Second treble capacitor", 220.0e-12));
            netlist.resistor(K_SECOND, K_TOP,
                             fit.resistor("third_resistor", "Third series resistor", 470000.0));
            netlist.capacitor(
                K_SECOND, K_TOP,
                fit.capacitor("third_capacitor", "Third treble capacitor", 220.0e-12));
            netlist.capacitor(K_COUPLED, K_BRIGHT,
                              fit.capacitor("bright_capacitor", "Bright capacitor", 68.0e-12));
            netlist.resistor(K_BRIGHT, K_TOP, present_series_ohms(bright ? 0.0 : 10000000.0));
            netlist.potentiometer(K_TOP, 0, 0, fit.pot("pot", "Pot", 250000.0));
            netlist.resistor(K_TOP, K_GRID, v3a.triode.source_ohms);
            netlist.capacitor(K_GRID, 0, grid_capacitance_farads(v3a.triode));
            netlist.output(K_GRID, 0);
            return netlist;
        }
    } // namespace

    FirstChannel::FirstChannel(AmplifierBench& bench)
        : gains_{LinearNetwork<K_STATES>(bench.sample_rate(), gain_netlist(bench.parts(), false)),
                 LinearNetwork<K_STATES>(bench.sample_rate(), gain_netlist(bench.parts(), true))},
          open_circuit_(fitted_v1a_plate(bench.parts()).open_circuit),
          deck_(bench, "Channel 1", fitted_v3a(bench.parts()), 0.0, MixLeg::Clean)
    {
    }

    std::uint32_t FirstChannel::switch_positions(const PanelValues& panel) const
    {
        return panel.is_on(Control::K_CH1_BRIGHT) ? 1u : 0u;
    }

    void FirstChannel::apply_switches(const PanelValues& panel)
    {
        gain_ = switch_positions(panel);
    }

    void FirstChannel::apply_knobs(const PanelValues& panel)
    {
        gains_[gain_].set_potentiometer(0, panel[Control::K_CH1_GAIN]);
        gains_[gain_].update();
        deck_.set_positions({panel[Control::K_CH1_BASS], panel[Control::K_CH1_MIDDLE],
                             panel[Control::K_CH1_TREBLE], panel[Control::K_CH1_VOLUME]});
    }

    void FirstChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        LinearNetwork<K_STATES>& gain = gains_[gain_];
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            output[i] = deck_.process_sample(gain.process_sample(input[i] * open_circuit_) *
                                             K_RELAY_NODE_DIVIDER);
        }
    }

    void FirstChannel::reset()
    {
        for (LinearNetwork<K_STATES>& gain : gains_)
        {
            gain.reset();
        }
        deck_.reset();
    }

    void FirstChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        deck_.take_newton_tally(into);
    }
} // namespace SushiDSP::Hv4Parts
