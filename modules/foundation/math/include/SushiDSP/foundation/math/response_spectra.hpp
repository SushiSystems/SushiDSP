/**************************************************************************/
/* response_spectra.hpp                                                   */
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
 * @file response_spectra.hpp
 * @brief Holds an impulse response as the spectra of its partitions.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <vector>

namespace SushiDSP
{
    /// @brief Holds an impulse response cut into partitions, each transformed once. It never
    /// changes after construction. Control thread to build, any thread to read.
    class ResponseSpectra
    {
        public:
            /// @brief Cuts and transforms an impulse response.
            /// @param partition_size The partition in samples; a power of two.
            /// @param samples The impulse response; an empty one yields one silent partition.
            /// @param length How many samples it holds.
            ResponseSpectra(std::uint32_t partition_size, const float* samples,
                            std::uint32_t length);

            /// @brief Returns the partition in samples.
            std::uint32_t partition_size() const noexcept;

            /// @brief Returns how many partitions the response fills.
            std::uint32_t partition_count() const noexcept;

            /// @brief Returns the real part of one partition's twice-as-long spectrum.
            const float* real(std::uint32_t partition) const noexcept;

            /// @brief Returns the imaginary part of one partition's spectrum.
            const float* imaginary(std::uint32_t partition) const noexcept;

            /// @brief Counts the partitions a response of some length fills, one at the least.
            static std::uint32_t partitions_for(std::uint32_t partition_size, std::uint32_t length);

        private:
            std::uint32_t partition_size_;
            std::uint32_t partition_count_;
            std::vector<float> real_;
            std::vector<float> imaginary_;
    };
} // namespace SushiDSP
