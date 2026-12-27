/**************************************************************************/
/* jmc90_tone_deck.hpp                                                    */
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
 * @file jmc90_tone_deck.hpp
 * @brief Declares V1, the tone stack and the send's op-amp, which both channels share.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/stages/plate_feedback_triode_stage.hpp>

namespace SushiDSP::Jmc90Parts
{
    /// @brief V1a inside the feedback from its cathode follower, the tone stack and the send.
    class ToneDeck
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit ToneDeck(AmplifierBench& bench);

            /// @brief Moves the three tone pots.
            void apply_knobs(const PanelValues& panel);

            /// @brief Processes one sample from IC4's output to the send.
            float process_sample(float input);

            /// @brief Returns the deck to rest.
            void reset();

            /// @brief Adds the Newton solves run since the last call to @p into. Audio thread.
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
            {
                v1_.take_newton_tally(into);
            }

        private:
            /// @brief V1a with V1b's feedback.
            PlateFeedbackTriodeStage v1_;

            /// @brief The tone stack behind V1b's output capacitor, and the divider after it.
            LoadedToneStack tone_;
    };
} // namespace SushiDSP::Jmc90Parts
