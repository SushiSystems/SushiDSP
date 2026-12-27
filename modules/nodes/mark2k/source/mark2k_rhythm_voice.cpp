/**************************************************************************/
/* mark2k_rhythm_voice.cpp                                                */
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
 * @file mark2k_rhythm_voice.cpp
 * @brief Implements the Mark IIK's rhythm channel from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark2k_rhythm_voice.hpp"

#include "mark2k_parameters.hpp"
#include "mark2k_supplies.hpp"

namespace SushiDSP::Mark2kParts
{
    namespace
    {
        /// @brief Returns the bridge into V2A's own 680 kOhm and 47 pF.
        CoupledDividerComponents bridge_parts(const FrontEnd& front, const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = front.output_impedance();
            parts.coupling_farads = K_V1B_COUPLING_FARADS;
            parts.coupled_shunt_ohms = K_V1B_COUPLED_OHMS;
            parts.series_ohms = K_BRIDGE_OHMS;
            parts.series_farads = K_BRIDGE_FARADS;
            parts.shunt_ohms = K_V2A_GRID_OHMS;
            parts.shunt_farads = K_V2A_GRID_FARADS;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the loop network with the lead master's switch open.
        CoupledDividerComponents send_parts(const BiasedTriodeStage& source)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = LoopNetwork::K_COUPLING_FARADS;
            parts.series_ohms = LoopNetwork::K_SERIES_OHMS + LoopNetwork::K_SEND_OHMS;
            parts.shunt_ohms = LoopNetwork::K_SHUNT_OHMS;
            parts.grid_farads = LoopNetwork::K_GRID_FARADS;
            return parts;
        }
    } // namespace

    RhythmVoice::RhythmVoice(AmplifierBench& bench)
        : front_(bench), v2a_(bench.build<BiasedTriodeStage>("V2A", K_V2A)),
          bridge_(bench.build<CoupledDivider>("Bridge", bridge_parts(front_, v2a_))),
          send_(bench.build<CoupledDivider>("Send", send_parts(v2a_)))
    {
    }

    std::uint32_t RhythmVoice::switch_positions(const PanelValues& panel) const
    {
        return (panel.is_on(Control::K_BRIGHT) ? 1u : 0u) |
               (panel.is_on(Control::K_BASS_SHIFT) ? 2u : 0u) |
               (panel.is_on(Control::K_TREBLE_SHIFT) ? 4u : 0u);
    }

    void RhythmVoice::apply_switches(const PanelValues& panel)
    {
        front_.apply_switches(panel, panel.is_on(Control::K_TREBLE_SHIFT));
    }

    void RhythmVoice::apply_knobs(const PanelValues& panel)
    {
        front_.apply_knobs(panel);
    }

    void RhythmVoice::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float grid = bridge_.process_sample(front_.process_sample(input[i]));
            output[i] = send_.process_sample(v2a_.process_sample(grid));
        }
    }

    void RhythmVoice::reset()
    {
        front_.reset();
        v2a_.reset();
        bridge_.reset();
        send_.reset();
    }

    void RhythmVoice::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        front_.take_newton_tally(into);
        v2a_.take_newton_tally(into);
    }
} // namespace SushiDSP::Mark2kParts
