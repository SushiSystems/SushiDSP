/**************************************************************************/
/* input_spectra.cpp                                                      */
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
 * @file input_spectra.cpp
 * @brief Implements the past input of a convolution and its product with a response.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/math/input_spectra.hpp>

#include <algorithm>
#include <cassert>

namespace SushiDSP
{
    InputSpectra::InputSpectra(std::uint32_t partition_size, std::uint32_t partition_count)
        : partition_size_(partition_size), partition_count_(partition_count),
          fft_(partition_size * 2u), window_(partition_size * 2u, 0.0f),
          real_(static_cast<std::size_t>(partition_count) * partition_size * 2u, 0.0f),
          imaginary_(real_.size(), 0.0f), sum_real_(window_.size(), 0.0f),
          sum_imaginary_(window_.size(), 0.0f), time_(window_.size(), 0.0f)
    {
        assert(partition_size_ > 0 && partition_count_ > 0 && "a past needs a block to keep");
    }

    void InputSpectra::push(const float* block)
    {
        // The window holds the last block and this one (modules/foundation/math/README.md).
        const auto half = window_.begin() + partition_size_;
        std::copy(half, window_.end(), window_.begin());
        std::copy_n(block, partition_size_, half);

        newest_ = (newest_ + 1u) % partition_count_;
        const std::size_t offset = static_cast<std::size_t>(newest_) * window_.size();
        fft_.forward(window_.data(), real_.data() + offset, imaginary_.data() + offset);
    }

    void InputSpectra::convolve(const ResponseSpectra& response, float* output)
    {
        assert(response.partition_size() == partition_size_ &&
               response.partition_count() <= partition_count_ && "the response does not fit");

        const std::uint32_t bins = partition_size_ * 2u;
        float* const __restrict sum_real = sum_real_.data();
        float* const __restrict sum_imaginary = sum_imaginary_.data();
        std::fill_n(sum_real, bins, 0.0f);
        std::fill_n(sum_imaginary, bins, 0.0f);

        // Partition k meets the block pushed k calls ago.
        const std::uint32_t partitions = response.partition_count();
        for (std::uint32_t partition = 0; partition < partitions; ++partition)
        {
            const std::size_t offset =
                static_cast<std::size_t>((newest_ + partition_count_ - partition) %
                                         partition_count_) *
                bins;
            const float* const __restrict x_real = real_.data() + offset;
            const float* const __restrict x_imaginary = imaginary_.data() + offset;
            const float* const __restrict h_real = response.real(partition);
            const float* const __restrict h_imaginary = response.imaginary(partition);
            for (std::uint32_t bin = 0; bin < bins; ++bin)
            {
                sum_real[bin] += x_real[bin] * h_real[bin] - x_imaginary[bin] * h_imaginary[bin];
                sum_imaginary[bin] +=
                    x_real[bin] * h_imaginary[bin] + x_imaginary[bin] * h_real[bin];
            }
        }

        fft_.inverse(sum_real, sum_imaginary, time_.data());
        std::copy_n(time_.begin() + partition_size_, partition_size_, output);
    }

    void InputSpectra::reset()
    {
        std::fill(window_.begin(), window_.end(), 0.0f);
        std::fill(real_.begin(), real_.end(), 0.0f);
        std::fill(imaginary_.begin(), imaginary_.end(), 0.0f);
        newest_ = 0;
    }

    std::uint32_t InputSpectra::partition_size() const noexcept
    {
        return partition_size_;
    }

    std::uint32_t InputSpectra::partition_count() const noexcept
    {
        return partition_count_;
    }
} // namespace SushiDSP
