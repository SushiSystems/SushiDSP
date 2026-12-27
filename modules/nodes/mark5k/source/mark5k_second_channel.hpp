/**************************************************************************/
/* mark5k_second_channel.hpp                                              */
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
 * @file mark5k_second_channel.hpp
 * @brief Declares channel 2 of the Mark VK in one of its three modes.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/networks/gain_control.hpp>
#include <SushiDSP/foundation/circuits/networks/master_control.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

#include "mark5k_equalizer.hpp"
#include "mark5k_tone_network.hpp"

namespace SushiDSP::Mark5kParts
{
    /// @brief The positions of channel 2's mode switch, in the panel's order.
    enum class SecondMode : std::uint8_t
    {
        Edge,   /**< V1A over 147 kOhm, the stack behind 475 kOhm. */
        Crunch, /**< The stack driven straight, V1B fed from the lower tap. */
        MarkOne /**< The 250 kOhm slope and V2A's cathode fully bypassed. */
    };

    /// @brief Channel 2: V1A, the gain pot, V2A, the tone stack, V1B, V3A and the equalizer.
    class SecondChannel final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            SecondChannel(AmplifierBench& bench, SecondMode mode);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief The four gain stages, in signal order.
            BiasedTriodeStage v1a_, v2a_, v1b_, v3a_;

            /// @brief The gain pot between V1A and V2A.
            GainControl gain_;

            /// @brief The tone stack and the ladder behind it.
            ToneNetwork tone_;

            /// @brief The divider between V1B and V3A.
            CoupledDivider v3a_input_;

            /// @brief The master pot and its treble leg.
            MasterControl master_;

            /// @brief The panel's equalizer.
            Equalizer equalizer_;

            /// @brief Where V1B's grid taps the ladder.
            double ladder_position_;
    };
} // namespace SushiDSP::Mark5kParts
