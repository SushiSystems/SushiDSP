/**************************************************************************/
/* amp5051_input_stage.hpp                                                */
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
 * @file amp5051_input_stage.hpp
 * @brief Defines the 5051's input network and V1A, which both channels start with.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>

#include "amp5051_supplies.hpp"

namespace SushiDSP::Amp5051Parts
{
    /// @brief The grid stoppers against V1A's input capacitance, and V1A.
    class InputStage
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit InputStage(AmplifierBench& bench)
                : v1a_(bench.build<BiasedTriodeStage>("V1A", K_V1A))
            {
                constexpr double K_TWO_PI = 6.283185307179586;
                stopper_.set_one_pole_low_pass(
                    bench.sample_rate(),
                    1.0 / (K_TWO_PI * K_INPUT_SOURCE_OHMS * v1a_.input_capacitance_farads()));
            }

            /// @brief Processes one sample from the input jack to V1A's open-circuit plate.
            float process_sample(float input)
            {
                return v1a_.process_sample(stopper_.process_sample(input));
            }

            /// @brief Returns what V1A drives its load through.
            [[nodiscard]] FirstOrderImpedance output_impedance() const
            {
                return v1a_.output_impedance();
            }

            /// @brief Returns both to rest.
            void reset()
            {
                stopper_.reset();
                v1a_.reset();
            }

            /// @brief Adds the Newton solves run since the last call to @p into. Audio thread.
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
            {
                v1a_.take_newton_tally(into);
            }

        private:
            /// @brief The stoppers against the grid.
            Biquad stopper_;

            /// @brief V1A.
            BiasedTriodeStage v1a_;
    };
} // namespace SushiDSP::Amp5051Parts
