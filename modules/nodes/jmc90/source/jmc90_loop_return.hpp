/**************************************************************************/
/* jmc90_loop_return.hpp                                                  */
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
 * @file jmc90_loop_return.hpp
 * @brief Declares what stands between the JMC 90's effects loop and its phase inverter.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/plate_feedback_triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>

#include "jmc90_inverting_amplifier.hpp"

namespace SushiDSP::Jmc90Parts
{
    /// @brief The return's op-amp, V2a with the presence in its cathode, V2b inside its plate
    /// feedback, and the master of the channel in use.
    class LoopReturn final : public PanelStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit LoopReturn(AmplifierBench& bench);

            [[nodiscard]] std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief The control that is the master of the channel in use.
            std::size_t master_control_;

            /// @brief The presence V2a's bypass was last derived for; negative before the first.
            float applied_presence_ = -1.0f;

            /// @brief IC5a.
            InvertingAmplifier return_;

            /// @brief V2a.
            BiasedTriodeStage v2a_;

            /// @brief The coupling capacitor behind it.
            Biquad v2a_coupling_;

            /// @brief V2b.
            PlateFeedbackTriodeStage v2b_;

            /// @brief IC8 with the master in its feedback.
            InvertingAmplifier master_;
    };
} // namespace SushiDSP::Jmc90Parts
