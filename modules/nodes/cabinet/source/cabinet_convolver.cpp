/**************************************************************************/
/* cabinet_convolver.cpp                                                  */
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
 * @file cabinet_convolver.cpp
 * @brief Implements the convolution whose response may change while it plays.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cabinet_convolver.hpp>

#include <algorithm>

#include <SushiDSP/foundation/math/partitioned_convolution.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Makes a past as long as the longest response at a rate.
        InputSpectra past_at(double sample_rate)
        {
            const std::uint32_t partition = PartitionedConvolution::partition_size_for(sample_rate);
            return InputSpectra(partition,
                                ResponseSpectra::partitions_for(
                                    partition, CabinetConvolver::longest_response(sample_rate)));
        }
    } // namespace

    std::uint32_t CabinetConvolver::longest_response(double sample_rate)
    {
        return static_cast<std::uint32_t>(K_LONGEST_RESPONSE_MS * sample_rate / 1000.0);
    }

    CabinetConvolver::CabinetConvolver(double sample_rate)
        : past_(past_at(sample_rate)), gathered_(past_.partition_size(), 0.0f),
          played_(past_.partition_size(), 0.0f), incoming_(past_.partition_size(), 0.0f)
    {
    }

    void CabinetConvolver::publish(const std::vector<float>& samples)
    {
        slot_.publish(std::make_unique<ResponseSpectra>(
            past_.partition_size(), samples.data(), static_cast<std::uint32_t>(samples.size())));
    }

    void CabinetConvolver::reclaim()
    {
        slot_.reclaim();
    }

    bool CabinetConvolver::has_response() const noexcept
    {
        return slot_.has_active();
    }

    void CabinetConvolver::process(const float* input, float* output, std::uint32_t frames)
    {
        if (playing_ == nullptr)
        {
            playing_ = slot_.acquire_for_audio_thread();
        }
        std::uint32_t done = 0;
        while (done < frames)
        {
            // One cursor writes the input and reads the output, so their buffers may be the same.
            const std::uint32_t count = std::min(frames - done, past_.partition_size() - fill_);
            std::copy_n(input + done, count, gathered_.begin() + fill_);
            std::copy_n(played_.begin() + fill_, count, output + done);
            fill_ += count;
            done += count;
            if (fill_ == past_.partition_size())
            {
                play_partition();
                fill_ = 0;
            }
        }
    }

    void CabinetConvolver::play_partition()
    {
        past_.push(gathered_.data());
        past_.convolve(*playing_, played_.data());

        // The old response is read for the last time before the slot may free it.
        const ResponseSpectra* const newest = slot_.acquire_for_audio_thread();
        if (newest == playing_)
        {
            return;
        }
        past_.convolve(*newest, incoming_.data());
        const float step = 1.0f / static_cast<float>(incoming_.size());
        for (std::size_t i = 0; i < incoming_.size(); ++i)
        {
            played_[i] += static_cast<float>(i + 1u) * step * (incoming_[i] - played_[i]);
        }
        playing_ = newest;
    }

    void CabinetConvolver::reset()
    {
        past_.reset();
        std::fill(gathered_.begin(), gathered_.end(), 0.0f);
        std::fill(played_.begin(), played_.end(), 0.0f);
        fill_ = 0;
    }

    std::uint32_t CabinetConvolver::latency_samples() const noexcept
    {
        return past_.partition_size();
    }
} // namespace SushiDSP
