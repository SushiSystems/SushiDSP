/**************************************************************************/
/* jmc90_inverting_amplifier.hpp                                          */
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
 * @file jmc90_inverting_amplifier.hpp
 * @brief Declares the inverting op-amp the JMC 90's drive and master pots are the feedback of.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include <SushiDSP/foundation/circuits/linear_network.hpp>
#include <SushiDSP/foundation/core/part_bench.hpp>

#include "jmc90_supplies.hpp"

namespace SushiDSP::Jmc90Parts
{
    /// @brief The parts of an inverting op-amp stage.
    struct InvertingAmplifierComponents
    {
            double coupling_farads; ///< From the driving stage.
            double input_ohms;      ///< The driving stage's resistance and the input resistor.
            double feedback_ohms;   ///< The rheostat's track.
            double feedback_farads; ///< Beside it.
    };

    /// @brief Returns the drawing's parts with a person's changes, each noted on the bench.
    [[nodiscard]] InvertingAmplifierComponents fitted(PartBench& bench, const std::string& group,
                                                      InvertingAmplifierComponents drawn);

    /// @brief An inverting op-amp whose gain is a rheostat over its input resistor.
    class InvertingAmplifier
    {
        public:
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            InvertingAmplifier(double sample_rate, const InvertingAmplifierComponents& components);

            /// @brief Moves the rheostat. Audio-thread safe.
            /// @param position The fraction of the track in circuit, in [0, 1].
            void set_position(double position);

            /// @brief Processes one sample from the driving stage to the op-amp's output.
            float process_sample(float input)
            {
                return held_by_rails(network_.process_sample(input));
            }

            /// @brief Discharges both capacitors.
            void reset()
            {
                network_.reset();
            }

        private:
            /// @brief The coupling and feedback capacitors.
            LinearNetwork<2> network_;
    };
} // namespace SushiDSP::Jmc90Parts
