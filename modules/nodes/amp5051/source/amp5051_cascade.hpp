/**************************************************************************/
/* amp5051_cascade.hpp                                                    */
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
 * @file amp5051_cascade.hpp
 * @brief Declares the 5051's stages from V1B's grid to the effects loop's send.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/networks/coupled_divider.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>
#include <SushiDSP/foundation/circuits/stages/plate_feedback_triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>

namespace SushiDSP::Amp5051Parts
{
    /// @brief The positions of relay K1.
    enum class CascadeRelay : std::uint8_t
    {
        Rhythm, /**< 22 uF across V1B's cathode and 220 kOhm on V2A's grid. */
        Lead    /**< Both lifted. */
    };

    /// @brief V1B, V2A, V2B, V5B, V5A inside its plate feedback, the tone stack, the post gain
    /// and the send's follower.
    class Cascade
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            Cascade(AmplifierBench& bench, CascadeRelay relay);

            /// @brief Moves the tone pots and the post gain.
            /// @param post_gain The post gain's electrical position, in [0, 1].
            void apply_knobs(const PanelValues& panel, double post_gain);

            /// @brief Processes one sample from V1B's grid to the send.
            float process_sample(float grid_volts);

            /// @brief Returns the capacitance V1B's grid presents to the gain pot.
            [[nodiscard]] double input_capacitance_farads() const
            {
                return v1b_.input_capacitance_farads();
            }

            /// @brief Returns every stage to rest.
            void reset();

            /// @brief Adds the Newton solves run since the last call to @p into. Audio thread.
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept;

        private:
            /// @brief The four open stages, in signal order.
            BiasedTriodeStage v1b_, v2a_, v2b_, v5b_;

            /// @brief The stage that drives the tone stack.
            PlateFeedbackTriodeStage v5a_;

            /// @brief The dividers into V2A, V2B and V5B.
            CoupledDivider v2a_input_, v2b_input_, v5b_input_;

            /// @brief The coupling capacitors on either side of V5A.
            Biquad v5a_coupling_, tone_coupling_;

            /// @brief The tone stack with the post gain.
            LoadedToneStack tone_;
    };
} // namespace SushiDSP::Amp5051Parts
