/**************************************************************************/
/* hv4_second_channel.cpp                                                 */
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
 * @file hv4_second_channel.cpp
 * @brief Implements the HV-4's second channel from its preamplifier schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "hv4_second_channel.hpp"

#include <SushiDSP/foundation/core/part_group.hpp>

#include "hv4_parameters.hpp"
#include "hv4_supplies.hpp"

namespace SushiDSP::Hv4Parts
{
    namespace
    {
        /// @brief V2b: 120 kOhm over 680 Ohm and 1 uF, behind the gain rheostat.
        constexpr BiasedTriodeComponents K_V2B = stage_parts(680.0, 100000.0, 737000.0);

        /// @brief Returns C8, 3.3 MOhm beside 680 pF and the gain rheostat on V2b's grid.
        LinearNetwork<3>::Netlist gain_netlist(PartBench& bench, const BiasedTriodeStage& load)
        {
            constexpr std::size_t K_SOURCE = 1, K_PLATE = 2, K_COUPLED = 3, K_GRID = 4;

            const PartGroup fit(bench, "Channel 2 gain");
            LinearNetwork<3>::Netlist netlist;
            netlist.node_count = K_GRID;
            netlist.voltage_source(K_SOURCE, 0);
            netlist.resistor(K_SOURCE, K_PLATE, fitted_v1a_plate(bench).impedance_ohms);
            netlist.capacitor(K_PLATE, K_COUPLED,
                              fit.capacitor("coupling_capacitor", "Coupling capacitor", 0.01e-6));
            netlist.resistor(K_COUPLED, 0,
                             fit.resistor("load_resistor", "Resistor behind it", 220000.0));
            netlist.resistor(K_COUPLED, K_GRID,
                             fit.resistor("series_resistor", "Series resistor", 3300000.0));
            netlist.capacitor(K_COUPLED, K_GRID,
                              fit.capacitor("treble_capacitor", "Treble capacitor", 680.0e-12));
            netlist.potentiometer(K_GRID, 0, 0, fit.pot("pot", "Pot", 250000.0));
            netlist.capacitor(K_GRID, 0, load.input_capacitance_farads());
            netlist.output(K_GRID, 0);
            return netlist;
        }

        /// @brief Returns C11, 470 kOhm with its bright 470 pF, two 1 MOhm to ground and R26.
        CoupledDividerComponents divider_parts(PartBench& bench, const BiasedTriodeStage& source,
                                               bool bright)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 4.7e-9;
            parts.series_ohms = 470000.0;
            parts.series_farads = bright ? 470.0e-12 : 0.0;
            parts.shunt_ohms = 500000.0;
            parts = fitted(bench, "Channel 2 divider", parts);

            // The stopper and the grid are V3a's own parts.
            const GridStage v3a = fitted_v3a(bench);
            parts.stopper_ohms = v3a.triode.source_ohms;
            parts.grid_farads = grid_capacitance_farads(v3a.triode);
            return parts;
        }
    } // namespace

    SecondChannel::SecondChannel(AmplifierBench& bench)
        : v2b_(bench.build<BiasedTriodeStage>("V2B", K_V2B)),
          gain_(bench.sample_rate(), gain_netlist(bench.parts(), v2b_)),
          dividers_{CoupledDivider(bench.sample_rate(), divider_parts(bench.parts(), v2b_, false)),
                    CoupledDivider(bench.sample_rate(), divider_parts(bench.parts(), v2b_, true))},
          open_circuit_(fitted_v1a_plate(bench.parts()).open_circuit),
          deck_(bench, "Channel 2", fitted_v3a(bench.parts()), 0.0, MixLeg::Lead)
    {
    }

    std::uint32_t SecondChannel::switch_positions(const PanelValues& panel) const
    {
        return panel.is_on(Control::K_CH2_BRIGHT) ? 1u : 0u;
    }

    void SecondChannel::apply_switches(const PanelValues& panel)
    {
        divider_ = switch_positions(panel);
    }

    void SecondChannel::apply_knobs(const PanelValues& panel)
    {
        gain_.set_potentiometer(0, panel[Control::K_CH2_GAIN]);
        gain_.update();
        deck_.set_positions({panel[Control::K_CH2_BASS], panel[Control::K_CH2_MIDDLE],
                             panel[Control::K_CH2_TREBLE], panel[Control::K_CH2_VOLUME]});
    }

    void SecondChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        CoupledDivider& divider = dividers_[divider_];
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float plate = v2b_.process_sample(gain_.process_sample(input[i] * open_circuit_));
            output[i] = deck_.process_sample(divider.process_sample(plate) * K_RELAY_NODE_DIVIDER);
        }
    }

    void SecondChannel::reset()
    {
        v2b_.reset();
        gain_.reset();
        for (CoupledDivider& divider : dividers_)
        {
            divider.reset();
        }
        deck_.reset();
    }

    void SecondChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        v2b_.take_newton_tally(into);
        deck_.take_newton_tally(into);
    }
} // namespace SushiDSP::Hv4Parts
