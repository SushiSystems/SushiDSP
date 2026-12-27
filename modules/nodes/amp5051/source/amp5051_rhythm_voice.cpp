/**************************************************************************/
/* amp5051_rhythm_voice.cpp                                               */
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
 * @file amp5051_rhythm_voice.cpp
 * @brief Implements the 5051's rhythm channel from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "amp5051_rhythm_voice.hpp"

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

#include "amp5051_parameters.hpp"

namespace SushiDSP::Amp5051Parts
{
    namespace
    {
        /// @brief Returns the index of the network for the panel's two switches.
        std::uint32_t gain_index(const PanelValues& panel)
        {
            return (panel.is_on(Control::K_CRUNCH) ? 1u : 0u) |
                   (panel.is_on(Control::K_BRIGHT) ? 2u : 0u);
        }

        /// @brief Builds the network gain_index() counts @p index for.
        RhythmGain make_gain(AmplifierBench& bench, std::uint32_t index, const InputStage& source,
                             const Cascade& load)
        {
            return RhythmGain(bench, {(index & 1u) != 0u, (index & 2u) != 0u},
                              source.output_impedance(), load.input_capacitance_farads());
        }
    } // namespace

    RhythmVoice::RhythmVoice(AmplifierBench& bench)
        : input_(bench), cascade_(bench, CascadeRelay::Rhythm),
          gains_{make_gain(bench, 0, input_, cascade_), make_gain(bench, 1, input_, cascade_),
                 make_gain(bench, 2, input_, cascade_), make_gain(bench, 3, input_, cascade_)}
    {
    }

    std::uint32_t RhythmVoice::switch_positions(const PanelValues& panel) const
    {
        return gain_index(panel);
    }

    void RhythmVoice::apply_switches(const PanelValues& panel)
    {
        gain_ = gain_index(panel);
    }

    void RhythmVoice::apply_knobs(const PanelValues& panel)
    {
        gains_[gain_].set_position(audio_taper_position(panel[Control::K_RHYTHM_PRE_GAIN]));
        cascade_.apply_knobs(panel, post_gain_position(panel[Control::K_RHYTHM_POST_GAIN]));
    }

    void RhythmVoice::process(const float* input, float* output, std::uint32_t samples)
    {
        RhythmGain& gain = gains_[gain_];
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            output[i] =
                cascade_.process_sample(gain.process_sample(input_.process_sample(input[i])));
        }
    }

    void RhythmVoice::reset()
    {
        input_.reset();
        cascade_.reset();
        for (RhythmGain& gain : gains_)
        {
            gain.reset();
        }
    }

    void RhythmVoice::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        input_.take_newton_tally(into);
        cascade_.take_newton_tally(into);
    }
} // namespace SushiDSP::Amp5051Parts
