/**************************************************************************/
/* deconvolver.hpp                                                        */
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
 * @file deconvolver.hpp
 * @brief Declares the division of recordings by the sweep they were made with.
 * @author Mustafa Garip
 * @see docs/design/SUSHIDSP/DECONVOLVER.md
 */

#pragma once

#include <cstddef>
#include <vector>

#include <SushiDSP/foundation/math/fft.hpp>

namespace SushiDSP
{
    /// @brief Divides recordings by a sweep in the frequency domain. The sweep is transformed once,
    /// in the constructor. Allocates, so it stays off the audio thread; one thread at a time.
    class Deconvolver
    {
        public:
            /// @brief Prepares the division.
            /// @param sweep The sound that was played, without the silence round it.
            /// @param longest_recording Length of the longest recording respond() will be given.
            /// @pre The sweep is not silent.
            Deconvolver(const std::vector<float>& sweep, std::size_t longest_recording);

            /// @brief Computes the impulse response between the sweep and a recording of it.
            /// @param length How much of the response is returned.
            /// @return The response; its first sample answers the sweep's first sample had that been
            /// recorded at the recording's first.
            /// @pre recording.size() is at most longest_recording, and so is length.
            std::vector<float> respond(const std::vector<float>& recording,
                                       std::size_t length) const;

        private:
            Fft fft_;
            std::vector<float> inverse_real_;
            std::vector<float> inverse_imaginary_;
    };
} // namespace SushiDSP
