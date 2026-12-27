/**************************************************************************/
/* onset_detector.hpp                                                     */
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
 * @file onset_detector.hpp
 * @brief Declares the detector that marks the sample a string is struck on.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/math/biquad.hpp>

namespace SushiDSP::PitchShifterParts
{
    /// @brief Marks an attack where the level above 3 kHz leaps over its own recent past.
    class OnsetDetector
    {
        public:
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            explicit OnsetDetector(double sample_rate);

            /// @brief Takes one sample and reports whether an attack starts on it.
            [[nodiscard]] bool process_sample(float sample);

            /// @brief Forgets the past.
            void reset();

        private:
            /// @brief The high-pass that leaves the pick.
            Biquad high_pass_;

            /// @brief What the peak keeps of itself per sample.
            float peak_decay_;

            /// @brief How far the past level moves toward the peak per sample, rising and falling.
            float past_rise_, past_fall_;

            /// @brief The least distance between two attacks, in samples.
            std::uint32_t hold_samples_;

            /// @brief The peak and the level before it.
            float peak_ = 0.0f, past_ = 0.0f;

            /// @brief The samples left before another attack may be marked.
            std::uint32_t held_ = 0;
    };
} // namespace SushiDSP::PitchShifterParts
