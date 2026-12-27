/**************************************************************************/
/* binaural_decoder.cpp                                                   */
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
 * @file binaural_decoder.cpp
 * @brief Re-blocks sixteen channels onto one partition and sums 32 convolutions into two ears.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/room/binaural_decoder.hpp>

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include <SushiDSP/foundation/math/partitioned_convolution.hpp>

namespace SushiDSP::room
{
    namespace
    {
        /// @brief Adds count values of source onto destination.
        void accumulate(const float* __restrict source, float* __restrict destination,
                        std::uint32_t count) noexcept
        {
            for (std::uint32_t i = 0; i < count; ++i)
            {
                destination[i] += source[i];
            }
        }
    } // namespace

    BinauralDecoder::BinauralDecoder() : partition_size_(0), fill_(0)
    {
    }

    void BinauralDecoder::prepare(const HrtfSet& set, double sample_rate,
                                  std::uint32_t max_block_frames)
    {
        static_cast<void>(max_block_frames);
        const std::vector<float>& filters = set.decoder_filters();
        const std::size_t expected =
            static_cast<std::size_t>(K_EARS) * K_CHANNELS * HrtfSet::K_DECODER_TAPS;
        if (set.decoder_order() != AmbisonicEncoder::K_ORDER || filters.size() != expected)
        {
            throw std::runtime_error("BinauralDecoder: the set carries no third-order decoder");
        }

        const std::uint32_t partition_size =
            PartitionedConvolution::partition_size_for(sample_rate);
        std::vector<PartitionedConvolution> convolvers;
        convolvers.reserve(static_cast<std::size_t>(K_EARS) * K_CHANNELS);
        for (std::uint32_t filter = 0; filter < K_EARS * K_CHANNELS; ++filter)
        {
            convolvers.emplace_back(partition_size,
                                    filters.data() +
                                        static_cast<std::size_t>(filter) * HrtfSet::K_DECODER_TAPS,
                                    HrtfSet::K_DECODER_TAPS);
        }

        // Every buffer is sized here and only here: process() allocates nothing.
        convolvers_ = std::move(convolvers);
        input_partition_.assign(static_cast<std::size_t>(K_CHANNELS) * partition_size, 0.0f);
        output_partition_.assign(static_cast<std::size_t>(K_EARS) * partition_size, 0.0f);
        scratch_.assign(partition_size, 0.0f);
        partition_size_ = partition_size;
        fill_ = 0;
    }

    bool BinauralDecoder::ready() const noexcept
    {
        return partition_size_ != 0;
    }

    std::uint32_t BinauralDecoder::latency_frames() const noexcept
    {
        return partition_size_;
    }

    void BinauralDecoder::process(const float* const* inputs, float* left, float* right,
                                  std::uint32_t frames) noexcept
    {
        const std::uint32_t partition_size = partition_size_;
        float* const __restrict input_partition = input_partition_.data();
        const float* const __restrict output_partition = output_partition_.data();
        std::uint32_t done = 0;
        while (done < frames)
        {
            const std::uint32_t count = std::min(frames - done, partition_size - fill_);

            // One cursor reads output and writes input; see modules/nodes/room/source/README.md.
            std::copy_n(output_partition + fill_, count, left + done);
            std::copy_n(output_partition + partition_size + fill_, count, right + done);
            for (std::uint32_t channel = 0; channel < K_CHANNELS; ++channel)
            {
                std::copy_n(inputs[channel] + done, count,
                            input_partition + static_cast<std::size_t>(channel) * partition_size +
                                fill_);
            }

            fill_ += count;
            done += count;
            if (fill_ == partition_size)
            {
                decode_partition();
                fill_ = 0;
            }
        }
    }

    void BinauralDecoder::decode_partition() noexcept
    {
        const std::uint32_t partition_size = partition_size_;
        const float* const input_partition = input_partition_.data();
        float* const output_partition = output_partition_.data();
        float* const scratch = scratch_.data();

        // Every channel is transformed twice; see modules/nodes/room/source/README.md.
        for (std::uint32_t ear = 0; ear < K_EARS; ++ear)
        {
            float* const ear_output =
                output_partition + static_cast<std::size_t>(ear) * partition_size;
            std::fill_n(ear_output, partition_size, 0.0f);
            for (std::uint32_t channel = 0; channel < K_CHANNELS; ++channel)
            {
                convolvers_[static_cast<std::size_t>(ear) * K_CHANNELS + channel].process(
                    input_partition + static_cast<std::size_t>(channel) * partition_size, scratch);
                accumulate(scratch, ear_output, partition_size);
            }
        }
    }

    void BinauralDecoder::reset() noexcept
    {
        for (PartitionedConvolution& convolver : convolvers_)
        {
            convolver.reset();
        }
        std::fill(input_partition_.begin(), input_partition_.end(), 0.0f);
        std::fill(output_partition_.begin(), output_partition_.end(), 0.0f);
        fill_ = 0;
    }
} // namespace SushiDSP::room
