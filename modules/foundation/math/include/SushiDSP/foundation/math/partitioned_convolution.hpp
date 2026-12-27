/**************************************************************************/
/* partitioned_convolution.hpp                                            */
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
 * @file partitioned_convolution.hpp
 * @brief Declares uniform-partitioned FFT convolution against a fixed impulse response.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>

#include <SushiDSP/foundation/math/input_spectra.hpp>
#include <SushiDSP/foundation/math/response_spectra.hpp>

namespace SushiDSP
{
    /// @brief Convolves a stream, block by block, with one impulse response. Allocation-free after
    /// construction.
    class PartitionedConvolution
    {
        public:
            /// @brief Transforms every partition of the impulse response.
            /// @param partition_size The block in samples; a power of two.
            /// @param impulse_response The impulse response.
            /// @param impulse_length How many samples it holds.
            PartitionedConvolution(std::uint32_t partition_size, const float* impulse_response,
                                   std::uint32_t impulse_length);

            /// @brief Convolves one block of partition_size() samples.
            void process(const float* input, float* output);

            /// @brief Returns the block in samples.
            std::uint32_t partition_size() const;

            /// @brief Returns how many partitions the impulse response fills.
            std::uint32_t partition_count() const;

            /// @brief Forgets the past input and keeps the impulse response.
            void reset();

            /// @brief Chooses the partition for a sample rate.
            /// @return 128 at or below 50 kHz, 256 above.
            static std::uint32_t partition_size_for(double sample_rate);

        private:
            ResponseSpectra response_;
            InputSpectra past_;
    };
} // namespace SushiDSP
