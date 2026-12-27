/**************************************************************************/
/* triple_krown_high_channel.cpp                                          */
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
 * @file triple_krown_high_channel.cpp
 * @brief Implements channel 3 of the Triple Krown.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/triple_krown/README.md
 */

#include "triple_krown_high_channel.hpp"

#include <SushiDSP/foundation/circuits/stages/cathode_follower.hpp>

#include "triple_krown_gain_channels.hpp"
#include "triple_krown_parameters.hpp"
#include "triple_krown_supplies.hpp"

namespace SushiDSP::TripleKrownParts
{
    namespace
    {
        constexpr std::size_t K_CHANNEL = 2;

        /// @brief V4A on this channel: 100 kOhm from D over a bare 39 kOhm, the cold clipper.
        constexpr BiasedTriodeComponents K_COLD_V4A{
            {Supply::K_D, 100000.0, 39000.0, 0.0}, {}, 320000.0, 200000.0};

        /// @brief Returns 20 nF, 330 kOhm and 220 kOhm from V4A, with its plate's 1 nF, to V4B.
        CoupledDividerComponents v4b_input_parts(const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.source_farads = 1.0e-9;
            parts.coupling_farads = 0.02e-6;
            parts.shunt_ohms = 330000.0;
            parts.stopper_ohms = 220000.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }
    } // namespace

    HighChannel::HighChannel(AmplifierBench& bench)
        : v3a_(bench.build<BiasedTriodeStage>("V3A", K_V3A)),
          v3b_(bench.build<BiasedTriodeStage>("V3B", K_DRIVEN_STAGE)),
          v4a_(bench.build<BiasedTriodeStage>("V4A", K_COLD_V4A)),
          v4b_(bench.build<BiasedTriodeStage>("V4B", v4b_parts({2.2e-6, 0.0}, 290000.0))),
          gains_{bench.build<GainControl>("High gain", gain_parts(false, v3a_, v3b_)),
                 bench.build<GainControl>("High gain", gain_parts(true, v3a_, v3b_))},
          v4a_input_(bench.build<CoupledDivider>("Into V4A", interstage_parts(v3b_, v4a_))),
          v4b_input_(bench.build<CoupledDivider>("High into V4B", v4b_input_parts(v4a_, v4b_))),
          tone_stack_(bench.build<LoadedToneStack>("High tone stack", tone_stack_parts(680.0e-12)))
    {
    }

    std::uint32_t HighChannel::switch_positions(const PanelValues& panel) const
    {
        return panel.is_on(Control::of_channel(K_CHANNEL, ChannelControl::K_TIGHT)) ? 1u : 0u;
    }

    void HighChannel::apply_switches(const PanelValues& panel)
    {
        tight_ = switch_positions(panel);
    }

    void HighChannel::apply_knobs(const PanelValues& panel)
    {
        gains_[tight_].set_position(gain_position(panel, K_CHANNEL));
        tone_stack_.set_positions(tone_stack_positions(panel, K_CHANNEL));
    }

    void HighChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        const float follower_gain = static_cast<float>(K_TRIODE12_AX7_FOLLOWER.gain) * K_SEND_GAIN;
        GainControl& gain = gains_[tight_];
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float first = gain.process_sample(v3a_.process_sample(input[i]));
            const float second = v4a_input_.process_sample(v3b_.process_sample(first));
            const float third = v4b_input_.process_sample(v4a_.process_sample(second));
            output[i] = follower_gain * tone_stack_.process_sample(v4b_.process_sample(third));
        }
    }

    void HighChannel::reset()
    {
        for (BiasedTriodeStage* stage : {&v3a_, &v3b_, &v4a_, &v4b_})
        {
            stage->reset();
        }
        for (GainControl& gain : gains_)
        {
            gain.reset();
        }
        v4a_input_.reset();
        v4b_input_.reset();
        tone_stack_.reset();
    }

    void HighChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        for (BiasedTriodeStage* stage : {&v3a_, &v3b_, &v4a_, &v4b_})
        {
            stage->take_newton_tally(into);
        }
    }
} // namespace SushiDSP::TripleKrownParts
