/**************************************************************************/
/* mark2k_lead_voice.cpp                                                  */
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
 * @file mark2k_lead_voice.cpp
 * @brief Implements the Mark IIK's lead channel from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark2k_lead_voice.hpp"

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

#include "mark2k_parameters.hpp"
#include "mark2k_supplies.hpp"

namespace SushiDSP::Mark2kParts
{
    namespace
    {
        /// @brief V4A's 0.22 uF behind 22 kOhm, and with Lead Bright pulled.
        constexpr CathodeBypass K_V4A_BYPASS{0.22e-6, 22000.0}, K_V4A_BRIGHT_BYPASS{0.22e-6, 0.0};

        /// @brief V3B: 82 kOhm from C over 1.5 kOhm and 15 uF.
        constexpr BiasedTriodeComponents K_V3B{
            {Supply::K_C, 82000.0, 1500.0, 0.0}, {15.0e-6, 0.0}, 200000.0, 284000.0};

        /// @brief V4A: 270 kOhm from C over 3.3 kOhm.
        constexpr BiasedTriodeComponents K_V4A{
            {Supply::K_C, 270000.0, 3300.0, 0.0}, K_V4A_BYPASS, 55000.0, 304000.0};

        /// @brief Returns Lead Drive behind V1B's 100 kOhm and 680 kOhm.
        GainControlComponents lead_drive_parts(const FrontEnd& front, const BiasedTriodeStage& load)
        {
            GainControlComponents parts{};
            parts.source = front.output_impedance();
            parts.coupling_farads = K_V1B_COUPLING_FARADS;
            parts.coupled_shunt_ohms = K_V1B_COUPLED_OHMS;
            parts.series_ohms = 680000.0;
            parts.potentiometer_ohms = 1000000.0;
            parts.grid_leak_ohms = 470000.0;
            parts.grid_farads = load.input_capacitance_farads() + 120.0e-12;
            return parts;
        }

        /// @brief Returns the divider that brings V3B's plate down to V4A's grid.
        CoupledDividerComponents v4a_input_parts(const CathodeBypass& bypass,
                                                 const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.02e-6;
            parts.series_ohms = 270000.0;
            parts.shunt_ohms = 68000.0;
            parts.shunt_farads = 1.0e-9;
            parts.grid_farads = load.input_capacitance_farads(bypass);
            return parts;
        }

        /// @brief Returns V4A's path to V2A's grid: 100 kOhm and 500 pF beside the grid's own.
        CoupledDividerComponents lead_path_parts(const CathodeBypass& bypass,
                                                 const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance(bypass);
            parts.coupling_farads = 0.047e-6;
            parts.series_ohms = 220000.0;
            parts.series_farads = 250.0e-12;
            parts.shunt_ohms = 84900.0; // With the 3.3 MOhm bridge beside them.
            parts.shunt_farads = 500.0e-12 + K_V2A_GRID_FARADS + K_BRIDGE_FARADS;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the bridge from V1B, loaded by the node and by V4A's path.
        CoupledDividerComponents bridge_parts(const FrontEnd& front, const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = front.output_impedance();
            parts.coupling_farads = K_V1B_COUPLING_FARADS;
            parts.coupled_shunt_ohms = K_V1B_COUPLED_OHMS;
            parts.series_ohms = K_BRIDGE_OHMS;
            parts.series_farads = K_BRIDGE_FARADS;
            parts.shunt_ohms = 65800.0;
            parts.shunt_farads = 797.0e-12;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the loop network with the lead master's switch closed.
        MasterControlComponents lead_master_parts(const BiasedTriodeStage& source)
        {
            MasterControlComponents parts;
            parts.wiring = MasterWiring::Rheostat;
            parts.source = source.output_impedance();
            parts.coupling_farads = LoopNetwork::K_COUPLING_FARADS;
            parts.series_ohms = LoopNetwork::K_SERIES_OHMS;
            parts.pot_ohms = 250000.0;
            parts.load_series_ohms = LoopNetwork::K_SEND_OHMS;
            parts.load_ohms = LoopNetwork::K_SHUNT_OHMS;
            parts.load_farads = LoopNetwork::K_GRID_FARADS;
            return parts;
        }
    } // namespace

    LeadVoice::LeadVoice(AmplifierBench& bench)
        : front_(bench), v3b_(bench.build<BiasedTriodeStage>("V3B", K_V3B)),
          v4a_(bench.build<BiasedTriodeStage>("V4A", K_V4A)),
          v2a_(bench.build<BiasedTriodeStage>("V2A", K_V2A)),
          lead_drive_(bench.build<GainControl>("Lead drive", lead_drive_parts(front_, v3b_))),
          v4a_inputs_{
              bench.build<CoupledDivider>("Into V4A", v4a_input_parts(K_V4A_BYPASS, v3b_, v4a_)),
              bench.build<CoupledDivider>("Into V4A",
                                          v4a_input_parts(K_V4A_BRIGHT_BYPASS, v3b_, v4a_))},
          lead_paths_{
              bench.build<CoupledDivider>("Behind V4A", lead_path_parts(K_V4A_BYPASS, v4a_, v2a_)),
              bench.build<CoupledDivider>("Behind V4A",
                                          lead_path_parts(K_V4A_BRIGHT_BYPASS, v4a_, v2a_))},
          bridge_(bench.build<CoupledDivider>("Bridge", bridge_parts(front_, v2a_))),
          lead_master_(bench.build<MasterControl>("Send", lead_master_parts(v2a_)))
    {
    }

    std::uint32_t LeadVoice::switch_positions(const PanelValues& panel) const
    {
        return (panel.is_on(Control::K_BRIGHT) ? 1u : 0u) |
               (panel.is_on(Control::K_BASS_SHIFT) ? 2u : 0u) |
               (panel.is_on(Control::K_LEAD_BRIGHT) ? 4u : 0u);
    }

    void LeadVoice::apply_switches(const PanelValues& panel)
    {
        // The lead relay chain closes the treble shift with the channel.
        front_.apply_switches(panel, true);
        lead_bright_ = panel.is_on(Control::K_LEAD_BRIGHT) ? 1 : 0;
        v4a_.set_bypass(lead_bright_ != 0 ? K_V4A_BRIGHT_BYPASS : K_V4A_BYPASS);
    }

    void LeadVoice::apply_knobs(const PanelValues& panel)
    {
        front_.apply_knobs(panel);
        lead_drive_.set_position(audio_taper_position(panel[Control::K_LEAD_DRIVE]));
        lead_master_.set_position(audio_taper_position(panel[Control::K_LEAD_MASTER]));
    }

    void LeadVoice::process(const float* input, float* output, std::uint32_t samples)
    {
        CoupledDivider& v4a_input = v4a_inputs_[lead_bright_];
        CoupledDivider& lead_path = lead_paths_[lead_bright_];
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float rhythm = front_.process_sample(input[i]);
            const float first = v3b_.process_sample(lead_drive_.process_sample(rhythm));
            const float second = v4a_.process_sample(v4a_input.process_sample(first));
            const float mixed = lead_path.process_sample(second) + bridge_.process_sample(rhythm);
            output[i] = lead_master_.process_sample(v2a_.process_sample(mixed));
        }
    }

    void LeadVoice::reset()
    {
        front_.reset();
        for (BiasedTriodeStage* stage : {&v3b_, &v4a_, &v2a_})
        {
            stage->reset();
        }
        lead_drive_.reset();
        for (CoupledDivider* divider :
             {&v4a_inputs_[0], &v4a_inputs_[1], &lead_paths_[0], &lead_paths_[1], &bridge_})
        {
            divider->reset();
        }
        lead_master_.reset();
    }

    void LeadVoice::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        front_.take_newton_tally(into);
        for (BiasedTriodeStage* stage : {&v3b_, &v4a_, &v2a_})
        {
            stage->take_newton_tally(into);
        }
    }
} // namespace SushiDSP::Mark2kParts
