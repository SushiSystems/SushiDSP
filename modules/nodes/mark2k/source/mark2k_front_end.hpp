/**************************************************************************/
/* mark2k_front_end.hpp                                                   */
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
 * @file mark2k_front_end.hpp
 * @brief Declares the stages both Mark IIK channels start with.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/networks/loaded_tone_stack.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

namespace SushiDSP::Mark2kParts
{
    /// @brief V1A, the tone stack on its plate, Volume 1 and V1B.
    class FrontEnd
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit FrontEnd(AmplifierBench& bench);

            /// @brief Moves the pull switches.
            /// @param treble_shifted Whether the 750 pF stands beside the treble capacitor.
            void apply_switches(const PanelValues& panel, bool treble_shifted);

            /// @brief Moves the tone pots and Volume 1.
            void apply_knobs(const PanelValues& panel);

            /// @brief Processes one sample from the input to V1B's open-circuit plate.
            float process_sample(float input)
            {
                return v1b_.process_sample(
                    stacks_[stack_].process_sample(v1a_.process_sample(input)));
            }

            /// @brief Returns what V1B drives its load through.
            [[nodiscard]] FirstOrderImpedance output_impedance() const
            {
                return v1b_.output_impedance();
            }

            /// @brief Returns every stage to rest.
            void reset();

            /// @brief Adds the Newton solves run since the last call to @p into. Audio thread.
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept;

        private:
            /// @brief The two gain stages.
            BiasedTriodeStage v1a_, v1b_;

            /// @brief One stack per position of Treble Shift, Bright and Bass Shift, whose
            /// cathode capacitor changes what V1A drives the stack through.
            static constexpr std::size_t K_STACK_COUNT = 8;

            /// @brief The stack with Volume 1.
            std::array<LoadedToneStack, K_STACK_COUNT> stacks_;

            /// @brief The stack in circuit.
            std::size_t stack_ = 0;
    };
} // namespace SushiDSP::Mark2kParts
