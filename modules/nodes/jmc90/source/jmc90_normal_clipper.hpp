/**************************************************************************/
/* jmc90_normal_clipper.hpp                                               */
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
 * @file jmc90_normal_clipper.hpp
 * @brief Declares IC4a, channel A's drive stage with LEDs across its feedback.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/circuits/amplifier/amplifier_bench.hpp>
#include <SushiDSP/foundation/circuits/diode_clipped_network.hpp>

#include "jmc90_supplies.hpp"

namespace SushiDSP::Jmc90Parts
{
    /// @brief The preamp volume's op-amp: the pot splits between its input and its feedback, and
    /// two LEDs in each direction hold the feedback's voltage.
    class NormalClipper
    {
        public:
            /// @param bench Hands out the parts and the rate the stages run at.
            explicit NormalClipper(AmplifierBench& bench);

            /// @brief Moves the preamp volume. Audio-thread safe.
            /// @param position The pot's position in [0, 1]; 1 is the most drive.
            void set_position(double position);

            /// @brief Processes one sample from IC1's output to IC4's.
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
            /// @brief The coupling, treble and feedback capacitors.
            DiodeClippedNetwork<3> network_;
    };
} // namespace SushiDSP::Jmc90Parts
