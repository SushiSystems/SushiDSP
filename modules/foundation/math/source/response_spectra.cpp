/**************************************************************************/
/* response_spectra.cpp                                                   */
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
 * @file response_spectra.cpp
 * @brief Implements the spectra of an impulse response's partitions.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/math/response_spectra.hpp>

#include <algorithm>
#include <cassert>
#include <cstddef>

#include <SushiDSP/foundation/math/fft.hpp>

namespace SushiDSP
{
    ResponseSpectra::ResponseSpectra(std::uint32_t partition_size, const float* samples,
                                     std::uint32_t length)
        : partition_size_(partition_size), partition_count_(partitions_for(partition_size, length)),
          real_(static_cast<std::size_t>(partition_count_) * partition_size * 2u, 0.0f),
          imaginary_(real_.size(), 0.0f)
    {
        assert(partition_size_ > 0 && "partition_size must be non-zero");

        const std::uint32_t transform = partition_size_ * 2u;
        const Fft fft(transform);

        // The upper half of a padded partition stays zero (modules/foundation/math/README.md).
        std::vector<float> padded(transform, 0.0f);
        for (std::uint32_t partition = 0; partition < partition_count_; ++partition)
        {
            const std::uint32_t start = std::min(partition * partition_size_, length);
            const std::uint32_t count = std::min(partition_size_, length - start);
            std::fill(padded.begin(), padded.end(), 0.0f);
            std::copy_n(samples + start, count, padded.begin());
            const std::size_t offset = static_cast<std::size_t>(partition) * transform;
            fft.forward(padded.data(), real_.data() + offset, imaginary_.data() + offset);
        }
    }

    std::uint32_t ResponseSpectra::partition_size() const noexcept
    {
        return partition_size_;
    }

    std::uint32_t ResponseSpectra::partition_count() const noexcept
    {
        return partition_count_;
    }

    const float* ResponseSpectra::real(std::uint32_t partition) const noexcept
    {
        return real_.data() + static_cast<std::size_t>(partition) * partition_size_ * 2u;
    }

    const float* ResponseSpectra::imaginary(std::uint32_t partition) const noexcept
    {
        return imaginary_.data() + static_cast<std::size_t>(partition) * partition_size_ * 2u;
    }

    std::uint32_t ResponseSpectra::partitions_for(std::uint32_t partition_size,
                                                  std::uint32_t length)
    {
        if (partition_size == 0 || length == 0)
        {
            return 1;
        }
        return (length + partition_size - 1) / partition_size;
    }
} // namespace SushiDSP
