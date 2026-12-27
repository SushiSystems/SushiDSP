/**************************************************************************/
/* hv4_fourth_channel.cpp                                                 */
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
 * @file hv4_fourth_channel.cpp
 * @brief Implements the HV-4's fourth channel from its preamplifier schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "hv4_fourth_channel.hpp"

#include <SushiDSP/foundation/circuits/amplifier/fitted_parts.hpp>

#include "hv4_parameters.hpp"
#include "hv4_supplies.hpp"

namespace SushiDSP::Hv4Parts
{
    namespace
    {
        /// @brief V1b: 120 kOhm over 3.3 kOhm and 1 uF, behind the gain rheostat.
        constexpr BiasedTriodeComponents K_V1B = stage_parts(3300.0, 80000.0, 617000.0);

        /// @brief V2a's 680 ohms and 1 uF against 96.0 of mu and 41.55 kOhm of plate resistance
        /// over 120 kOhm beside the relay node's 500 kOhm: 3.39 dB of loss below the zero.
        constexpr double K_V2A_ZERO_HZ = 234.1, K_V2A_POLE_HZ = 345.6;

        /// @brief Returns C14, 220 kOhm and the gain rheostat beside 220 kOhm on V1b's grid.
        MasterControlComponents gain_parts(PartBench& bench, const BiasedTriodeStage& load)
        {
            MasterControlComponents parts{};
            parts.wiring = MasterWiring::Rheostat;
            parts.source = FirstOrderImpedance::resistor(fitted_v1a_plate(bench).impedance_ohms);
            parts.coupling_farads = 1.0e-9;
            parts.series_ohms = 220000.0;
            parts.pot_ohms = 250000.0;
            parts.load_ohms = 220000.0;
            parts.load_farads = load.input_capacitance_farads();
            return fitted(bench, "Channel 4 gain", parts);
        }

        /// @brief Returns C16, 470 kOhm over 220 kOhm, and V2a's stopper and leak.
        CoupledDividerComponents divider_parts(PartBench& bench, const BiasedTriodeStage& source,
                                               const DrawnTriode& v2a)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 2.2e-9;
            parts.series_ohms = 470000.0;
            parts.shunt_ohms = 220000.0;
            parts = fitted(bench, "Channel 4 divider", parts);

            // The stopper, the leak and the grid are V2a's own parts.
            parts.stopper_ohms = v2a.source_ohms;
            parts.grid_leak_ohms = v2a.grid_leak_ohms;
            parts.grid_farads = grid_capacitance_farads(v2a);
            return parts;
        }
    } // namespace

    FourthChannel::FourthChannel(AmplifierBench& bench)
        : FourthChannel(bench, fitted_v2a(bench.parts(), K_V2A_ZERO_HZ, K_V2A_POLE_HZ),
                        fitted_v3a(bench.parts()))
    {
    }

    FourthChannel::FourthChannel(AmplifierBench& bench, const GridStage& v2a, const GridStage& v3a)
        : v1b_(bench.build<BiasedTriodeStage>("V1B", K_V1B)),
          gain_(bench.sample_rate(), gain_parts(bench.parts(), v1b_)),
          divider_(bench.sample_rate(), divider_parts(bench.parts(), v1b_, v2a.triode)),
          lead_stage_(bench, v2a, 0.0), open_circuit_(fitted_v1a_plate(bench.parts()).open_circuit),
          deck_(bench, "Channel 4", v3a, v3a.triode.source_ohms, MixLeg::Lead)
    {
    }

    std::uint32_t FourthChannel::switch_positions(const PanelValues&) const
    {
        return 0;
    }

    void FourthChannel::apply_switches(const PanelValues&)
    {
    }

    void FourthChannel::apply_knobs(const PanelValues& panel)
    {
        gain_.set_position(panel[Control::K_CH4_GAIN]);
        deck_.set_positions({panel[Control::K_CH4_BASS], panel[Control::K_CH4_MIDDLE],
                             panel[Control::K_CH4_TREBLE], panel[Control::K_CH4_VOLUME]});
    }

    void FourthChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float plate = v1b_.process_sample(gain_.process_sample(input[i] * open_circuit_));
            output[i] =
                deck_.process_sample(lead_stage_.process_sample(divider_.process_sample(plate)));
        }
    }

    void FourthChannel::reset()
    {
        v1b_.reset();
        gain_.reset();
        divider_.reset();
        lead_stage_.reset();
        deck_.reset();
    }

    void FourthChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        v1b_.take_newton_tally(into);
        lead_stage_.take_newton_tally(into);
        deck_.take_newton_tally(into);
    }
} // namespace SushiDSP::Hv4Parts
