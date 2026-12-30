/**************************************************************************/
/* antialiased_transfer.hpp                                               */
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
 * @file antialiased_transfer.hpp
 * @brief Declares a memoryless stage's transfer, antialiased over each sample's step.
 * @author Mustafa Garip
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <cmath>

#include <SushiDSP/foundation/circuits/stages/stage_transfer.hpp>
#include <SushiDSP/foundation/circuits/stages/tabulated_transfer.hpp>

namespace SushiDSP
{
    /// @brief First-order antiderivative antialiasing of a stage: the output is the mean of the
    /// stage's transfer between the previous sample's input and this one's, read from its table.
    /// Derived in the grid knee antialiasing design spec in the version history section 15.
    class AntialiasedTransfer
    {
        public:
            /// @brief The step under which the mean gives way to the transfer at the midpoint; both
            /// agree to under 1e-7 V there.
            static constexpr double K_SMALLEST_STEP_VOLTS = 1.0e-4;

            /// @brief The input past which a sample is taken for a broken one.
            static constexpr double K_LARGEST_INPUT_VOLTS = 1.0e9;

            /// @brief Tabulates the stage. Control thread only; allocates.
            explicit AntialiasedTransfer(const StageTransfer& transfer) : table_(transfer)
            {
            }

            /// @brief Processes one sample. Audio-thread safe.
            /// @param input_volts The stage's input. A sample that is not finite, or lies past
            /// K_LARGEST_INPUT_VOLTS, repeats the one before it.
            /// @return The output in volts. Always finite.
            float process(float input_volts) noexcept
            {
                const double given = input_volts;
                const double input =
                    std::fabs(given) <= K_LARGEST_INPUT_VOLTS ? given : previous_input_;
                const double antiderivative = table_.antiderivative(input);
                const double step = input - previous_input_;
                double output = 0.0;
                if (has_previous_ && std::fabs(step) >= K_SMALLEST_STEP_VOLTS)
                {
                    output = (antiderivative - previous_antiderivative_) / step;
                }
                else
                {
                    output = table_.output(has_previous_ ? previous_input_ + 0.5 * step : input);
                    has_previous_ = true;
                }
                previous_input_ = input;
                previous_antiderivative_ = antiderivative;
                return static_cast<float>(output);
            }

            /// @brief Drops the previous sample, so the next one is the plain transfer.
            void reset() noexcept
            {
                has_previous_ = false;
                previous_input_ = 0.0;
                previous_antiderivative_ = 0.0;
            }

        private:
            /// @brief The stage's output and its antiderivative over the input.
            TabulatedTransfer table_;

            /// @brief Whether a previous sample exists to take the mean from.
            bool has_previous_ = false;

            /// @brief The previous sample's input.
            double previous_input_ = 0.0;

            /// @brief The antiderivative at the previous sample's input.
            double previous_antiderivative_ = 0.0;
    };
} // namespace SushiDSP
