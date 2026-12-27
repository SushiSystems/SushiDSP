/**************************************************************************/
/* gate_detector.hpp                                                      */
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
 * @file gate_detector.hpp
 * @brief Declares what tells a string from the noise under it.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/math/biquad.hpp>

#include "windowed_peak.hpp"

namespace SushiDSP::NoiseGateParts
{
    /// @brief The levels and the time a gate decides by.
    struct GateThresholds
    {
            float open_level;           ///< The peak that opens the gate, linear.
            float close_level;          ///< The peak under which it may close, linear.
            std::uint32_t hold_samples; ///< How long it stays open after the last such peak.
    };

    /// @brief What the detector hears in one sample.
    struct GateState
    {
            bool is_open;      ///< Whether the string sounds.
            float fall_factor; ///< How many times faster than a ringing string it falls.
    };

    /// @brief Follows the level between 120 Hz and 4 kHz, between the hum and the hiss.
    class GateDetector
    {
        public:
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            explicit GateDetector(double sample_rate);

            /// @brief Takes one sample and returns the gate's state on it.
            GateState process_sample(float sample, const GateThresholds& thresholds);

            /// @brief Forgets the past and closes the gate.
            void reset();

        private:
            Biquad high_pass_; ///< The hum filter.
            Biquad low_pass_;  ///< The hiss filter.

            /// @brief The level.
            WindowedPeak peak_;

            /// @brief What the ringing level keeps of itself per sample.
            float ringing_decay_;

            /// @brief The level a ringing string would still have.
            float ringing_peak_ = 0.0f;

            /// @brief Whether the gate is open.
            bool is_open_ = false;

            /// @brief The samples left before an open gate may close.
            std::uint32_t held_ = 0;
    };
} // namespace SushiDSP::NoiseGateParts
