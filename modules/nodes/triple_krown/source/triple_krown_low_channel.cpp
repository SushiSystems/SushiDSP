/**************************************************************************/
/* triple_krown_low_channel.cpp                                           */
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
 * @file triple_krown_low_channel.cpp
 * @brief Implements channel 2 of the Triple Krown.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/triple_krown/README.md
 */

#include "triple_krown_low_channel.hpp"

#include <SushiDSP/foundation/circuits/stages/cathode_follower.hpp>

#include "triple_krown_gain_channels.hpp"
#include "triple_krown_parameters.hpp"
#include "triple_krown_supplies.hpp"

namespace SushiDSP::TripleKrownParts
{
    namespace
    {
        constexpr std::size_t K_CHANNEL = 1;
    } // namespace

    LowChannel::LowChannel(AmplifierBench& bench)
        : v3a_(bench.build<BiasedTriodeStage>("V3A", K_V3A)),
          v4a_(bench.build<BiasedTriodeStage>("V4A", K_DRIVEN_STAGE)),
          v4b_(bench.build<BiasedTriodeStage>("V4B", v4b_parts({}, 320000.0))),
          gains_{bench.build<GainControl>("Low gain", gain_parts(false, v3a_, v4a_)),
                 bench.build<GainControl>("Low gain", gain_parts(true, v3a_, v4a_))},
          v4b_input_(bench.build<CoupledDivider>("Into V4B", interstage_parts(v4a_, v4b_))),
          tone_stack_(bench.build<LoadedToneStack>("Low tone stack", tone_stack_parts(500.0e-12)))
    {
    }

    std::uint32_t LowChannel::switch_positions(const PanelValues& panel) const
    {
        return panel.is_on(Control::of_channel(K_CHANNEL, ChannelControl::K_TIGHT)) ? 1u : 0u;
    }

    void LowChannel::apply_switches(const PanelValues& panel)
    {
        tight_ = switch_positions(panel);
    }

    void LowChannel::apply_knobs(const PanelValues& panel)
    {
        gains_[tight_].set_position(gain_position(panel, K_CHANNEL));
        tone_stack_.set_positions(tone_stack_positions(panel, K_CHANNEL));
    }

    void LowChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        const float follower_gain = static_cast<float>(K_TRIODE12_AX7_FOLLOWER.gain) * K_SEND_GAIN;
        GainControl& gain = gains_[tight_];
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float first = gain.process_sample(v3a_.process_sample(input[i]));
            const float second = v4b_input_.process_sample(v4a_.process_sample(first));
            output[i] = follower_gain * tone_stack_.process_sample(v4b_.process_sample(second));
        }
    }

    void LowChannel::reset()
    {
        for (BiasedTriodeStage* stage : {&v3a_, &v4a_, &v4b_})
        {
            stage->reset();
        }
        for (GainControl& gain : gains_)
        {
            gain.reset();
        }
        v4b_input_.reset();
        tone_stack_.reset();
    }

    void LowChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        for (BiasedTriodeStage* stage : {&v3a_, &v4a_, &v4b_})
        {
            stage->take_newton_tally(into);
        }
    }
} // namespace SushiDSP::TripleKrownParts
