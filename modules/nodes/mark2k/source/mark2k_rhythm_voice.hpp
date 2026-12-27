/**************************************************************************/
/* mark2k_rhythm_voice.hpp                                                */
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
 * @file mark2k_rhythm_voice.hpp
 * @brief Declares the Mark IIK's rhythm channel, from its input to the effects loop's send.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

#include "mark2k_front_end.hpp"

namespace SushiDSP::Mark2kParts
{
    /// @brief The rhythm channel: V1A, the tone stack, V1B, the bridge and V2A.
    class RhythmVoice final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit RhythmVoice(AmplifierBench& bench);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief V1A, the tone stack and V1B.
            FrontEnd front_;

            /// @brief V2A.
            BiasedTriodeStage v2a_;

            /// @brief The bridge between V1B and V2A.
            CoupledDivider bridge_;

            /// @brief V2A's plate to the send, the lead master out of circuit.
            CoupledDivider send_;
    };
} // namespace SushiDSP::Mark2kParts
