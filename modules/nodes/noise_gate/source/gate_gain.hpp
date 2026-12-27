/**************************************************************************/
/* gate_gain.hpp                                                          */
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
 * @file gate_gain.hpp
 * @brief Declares the gain a gate opens and closes with.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "gate_detector.hpp"

namespace SushiDSP::NoiseGateParts
{
    /// @brief How a gate moves.
    struct GateTravel
    {
            float floor_db;        ///< The gain of the closed gate, at most 0.
            float attack_samples;  ///< The samples a full opening takes.
            float release_samples; ///< The samples a full closing takes on a ringing string.
    };

    /// @brief Moves a gain open along a line in amplitude and closed along one in decibels.
    class GateGain
    {
        public:
            /// @brief Moves by one sample and returns the gain.
            float process_sample(const GateState& state, const GateTravel& travel);

            /// @brief Closes the gate to its floor at the next sample.
            void reset();

        private:
            /// @brief The gain, linear.
            float gain_ = 0.0f;
    };
} // namespace SushiDSP::NoiseGateParts
