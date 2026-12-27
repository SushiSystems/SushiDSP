/**************************************************************************/
/* fractional_reader.hpp                                                  */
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
 * @file fractional_reader.hpp
 * @brief Declares the band-limited read between the samples of a history.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <vector>

#include "sample_history.hpp"

namespace SushiDSP::PitchShifterParts
{
    /// @brief Reads a history between its samples through a windowed sinc, whose cutoff falls as
    /// the reader outruns the writer so that a raised pitch does not alias.
    class FractionalReader
    {
        public:
            /// @brief The kernel's length, and the samples it needs past the one it reads.
            static constexpr std::size_t K_TAPS = 32, K_LOOK_AHEAD = K_TAPS / 2;

            /// @brief How many semitones up the kernels cover, one kernel for each.
            static constexpr std::size_t K_CUTOFFS = 14;

            /// @brief Tabulates every kernel. Control thread only.
            FractionalReader();

            /// @brief Reads one point.
            /// @param position The point, in the history's sample numbers.
            /// @param cutoff The semitones, rounded up, the reader runs above the writer.
            /// @pre position is at least K_LOOK_AHEAD before the newest sample.
            [[nodiscard]] float read(const SampleHistory& history, double position,
                                     std::size_t cutoff) const;

        private:
            /// @brief How finely the space between two samples is tabulated.
            static constexpr std::size_t K_PHASES = 256;

            /// @brief Every kernel: cutoffs, then phases, then taps.
            std::vector<float> kernels_;
    };
} // namespace SushiDSP::PitchShifterParts
