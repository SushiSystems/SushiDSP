/**************************************************************************/
/* rektifier_lead_voice.hpp                                               */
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
 * @file rektifier_lead_voice.hpp
 * @brief Declares channels 2 and 3 of the Rektifier in one of their three modes.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/networks/gain_control.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

namespace SushiDSP::Rektifiers
{
    /// @brief The positions of the voicing switches, in the panel's order.
    enum class LeadMode : std::uint8_t
    {
        Raw,     /**< The gain network's 680 kOhm and 2 nF out of circuit. */
        Vintage, /**< Both in, the global feedback closed. */
        Modern   /**< Both in, the global feedback open. */
    };

    /// @brief Names the two channels that share this circuit.
    enum class LeadChannel : std::uint8_t
    {
        Two,  /**< The orange channel. */
        Three /**< The red channel. */
    };

    /// @brief Channel 2 or 3: V1a, the gain pot, V2a, the cold V2b, V3a and its follower, then
    /// the tone stack with its presence leg and the master.
    class LeadVoice final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            LeadVoice(AmplifierBench& bench, LeadChannel channel, LeadMode mode);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief The panel index of the channel's first control.
            std::size_t first_control_;

            /// @brief The first gain stage.
            BiasedTriodeStage v1a_;

            /// @brief The second gain stage.
            BiasedTriodeStage v2a_;

            /// @brief The cold-biased third stage.
            BiasedTriodeStage v2b_;

            /// @brief The stage the follower hangs from.
            BiasedTriodeStage v3a_;

            /// @brief The gain pot between V1a and V2a.
            GainControl gain_;

            /// @brief The network between V2a and V2b.
            CoupledDivider v2b_input_;

            /// @brief The network between V2b and V3a.
            CoupledDivider v3a_input_;

            /// @brief The tone stack, the presence leg and the master behind the follower.
            LoadedToneStack tone_stack_;
    };
} // namespace SushiDSP::Rektifiers
