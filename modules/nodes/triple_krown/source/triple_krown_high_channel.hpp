/**************************************************************************/
/* triple_krown_high_channel.hpp                                          */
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
 * @file triple_krown_high_channel.hpp
 * @brief Declares channel 3 of the Triple Krown.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/networks/gain_control.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

namespace SushiDSP::TripleKrownParts
{
    /// @brief Channel 3: V3A, the gain pot, V3B, the cold V4A, V4B, the tone stack,
    /// the presence and the master.
    class HighChannel final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit HighChannel(AmplifierBench& bench);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief The four gain stages, in signal order.
            BiasedTriodeStage v3a_, v3b_, v4a_, v4b_;

            /// @brief The gain pot's network with Tight open and closed.
            std::array<GainControl, 2> gains_;

            /// @brief The network in circuit.
            std::size_t tight_ = 0;

            /// @brief The network between V3B and V4A.
            CoupledDivider v4a_input_;

            /// @brief The network between V4A and V4B.
            CoupledDivider v4b_input_;

            /// @brief The tone stack, the presence leg and the master.
            LoadedToneStack tone_stack_;
    };
} // namespace SushiDSP::TripleKrownParts
