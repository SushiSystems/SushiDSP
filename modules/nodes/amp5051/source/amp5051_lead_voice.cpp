/**************************************************************************/
/* amp5051_lead_voice.cpp                                                 */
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
 * @file amp5051_lead_voice.cpp
 * @brief Implements the 5051's lead channel from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "amp5051_lead_voice.hpp"

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

#include "amp5051_parameters.hpp"

namespace SushiDSP::Amp5051Parts
{
    namespace
    {
        /// @brief Returns the lead gain pot: 470 kOhm beside 2.2 nF, then 1 nF past the track.
        GainControlComponents gain_parts(const InputStage& source, const Cascade& load)
        {
            GainControlComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.022e-6;
            parts.series_ohms = 470000.0;
            parts.series_farads = 2.2e-9;
            parts.track_shunt_ohms = 1000000.0;
            parts.potentiometer_ohms = 1000000.0;
            parts.bright_farads = 1.0e-9;
            parts.bright_shunt_ohms = 1000000.0;
            parts.stopper_ohms = 470000.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }
    } // namespace

    LeadVoice::LeadVoice(AmplifierBench& bench)
        : input_(bench), cascade_(bench, CascadeRelay::Lead),
          gain_(bench.build<GainControl>("Lead gain", gain_parts(input_, cascade_)))
    {
    }

    std::uint32_t LeadVoice::switch_positions(const PanelValues&) const
    {
        return 0;
    }

    void LeadVoice::apply_switches(const PanelValues&)
    {
    }

    void LeadVoice::apply_knobs(const PanelValues& panel)
    {
        gain_.set_position(audio_taper_position(panel[Control::K_PRE_GAIN]));
        cascade_.apply_knobs(panel, post_gain_position(panel[Control::K_POST_GAIN]));
    }

    void LeadVoice::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            output[i] =
                cascade_.process_sample(gain_.process_sample(input_.process_sample(input[i])));
        }
    }

    void LeadVoice::reset()
    {
        input_.reset();
        cascade_.reset();
        gain_.reset();
    }

    void LeadVoice::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        input_.take_newton_tally(into);
        cascade_.take_newton_tally(into);
    }
} // namespace SushiDSP::Amp5051Parts
