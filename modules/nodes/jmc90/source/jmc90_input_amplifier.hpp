/**************************************************************************/
/* jmc90_input_amplifier.hpp                                              */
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
 * @file jmc90_input_amplifier.hpp
 * @brief Declares IC1, the op-amp behind the JMC 90's input jack.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include <SushiDSP/foundation/circuits/linear_network.hpp>
#include <SushiDSP/foundation/core/part_bench.hpp>

#include "jmc90_supplies.hpp"

namespace SushiDSP::Jmc90Parts
{
    /// @brief What stands around one half of IC1.
    struct InputAmplifierComponents
    {
            double ground_ohms;              ///< From the inverting input toward ground.
            double ground_farads;            ///< In series with it.
            double feedback_farads;          ///< Beside the feedback resistor.
            double feedback_ohms = 100000.0; ///< From the output to the inverting input.
            double coupling_farads = 0.1e-6; ///< From the filter to the op-amp's input.
    };

    /// @brief Returns the drawing's parts with a person's changes, each noted on the bench.
    [[nodiscard]] InputAmplifierComponents fitted(PartBench& bench, const std::string& group,
                                                  InputAmplifierComponents drawn);

    /// @brief The input filter and a non-inverting op-amp with its gain rising out of the bass.
    class InputAmplifier
    {
        public:
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            InputAmplifier(double sample_rate, const InputAmplifierComponents& components);

            /// @brief Processes one sample from the jack to the op-amp's output.
            float process_sample(float input)
            {
                return held_by_rails(network_.process_sample(input));
            }

            /// @brief Discharges every capacitor.
            void reset()
            {
                network_.reset();
            }

        private:
            /// @brief The two input capacitors and the two around the op-amp.
            LinearNetwork<4> network_;
    };
} // namespace SushiDSP::Jmc90Parts
