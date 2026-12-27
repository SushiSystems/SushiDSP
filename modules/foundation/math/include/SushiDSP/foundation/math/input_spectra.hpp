/**************************************************************************/
/* input_spectra.hpp                                                      */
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
 * @file input_spectra.hpp
 * @brief Holds the past input of a convolution as spectra.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/math/fft.hpp>
#include <SushiDSP/foundation/math/response_spectra.hpp>

namespace SushiDSP
{
    /// @brief Holds the spectra of a stream's last blocks and convolves them with any response.
    /// What a response gives depends on the input alone, so a response may be exchanged for
    /// another between two blocks. Allocation-free after construction.
    class InputSpectra
    {
        public:
            /// @brief Makes a silent past.
            /// @param partition_size The block in samples; a power of two.
            /// @param partition_count How many blocks are kept: the longest response's partitions.
            InputSpectra(std::uint32_t partition_size, std::uint32_t partition_count);

            /// @brief Takes the next partition_size() samples of the stream.
            void push(const float* block);

            /// @brief Writes the newest block as a response makes it sound.
            /// @param response A response of this partition with no more partitions than are kept.
            /// @param output Receives partition_size() samples.
            void convolve(const ResponseSpectra& response, float* output);

            /// @brief Forgets the past.
            void reset();

            /// @brief Returns the block in samples.
            std::uint32_t partition_size() const noexcept;

            /// @brief Returns how many blocks are kept.
            std::uint32_t partition_count() const noexcept;

        private:
            std::uint32_t partition_size_;
            std::uint32_t partition_count_;
            std::uint32_t newest_ = 0;
            Fft fft_;
            std::vector<float> window_;
            std::vector<float> real_;
            std::vector<float> imaginary_;
            std::vector<float> sum_real_;
            std::vector<float> sum_imaginary_;
            std::vector<float> time_;
    };
} // namespace SushiDSP
