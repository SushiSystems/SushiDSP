/**************************************************************************/
/* input_history.cpp                                                      */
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
 * @file input_history.cpp
 * @brief Implements the memory of the last minutes a player's input was heard for.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/capture/input_history.hpp>

#include <algorithm>

namespace SushiDSP
{
    InputHistory::InputHistory(double sample_rate, double seconds)
        : offered_(static_cast<std::uint64_t>(sample_rate * std::max(0.0, seconds))),
          capacity_(offered_ + static_cast<std::uint64_t>(sample_rate * K_MARGIN_SECONDS)),
          ring_(new float[static_cast<std::size_t>(capacity_)])
    {
    }

    void InputHistory::write(const float* samples, std::uint32_t frames) noexcept
    {
        const std::uint64_t written = written_.load(std::memory_order_relaxed);
        const std::uint64_t at = written % capacity_;
        const std::uint64_t kept = std::min<std::uint64_t>(frames, capacity_);
        const std::uint64_t head = std::min(kept, capacity_ - at);
        std::copy_n(samples, head, ring_.get() + at);
        std::copy_n(samples + head, kept - head, ring_.get());
        written_.store(written + kept, std::memory_order_release);
    }

    std::uint64_t InputHistory::frames_heard() const noexcept
    {
        return written_.load(std::memory_order_acquire);
    }

    std::uint64_t InputHistory::oldest_frame() const noexcept
    {
        const std::uint64_t written = frames_heard();
        return written > offered_ ? written - offered_ : 0;
    }

    std::vector<float> InputHistory::copy_from(std::uint64_t first) const
    {
        const std::uint64_t end = frames_heard();
        const std::uint64_t begin = std::max(first, oldest_frame());
        if (begin >= end)
        {
            return {};
        }
        const std::uint64_t count = end - begin;
        const std::uint64_t at = begin % capacity_;
        const std::uint64_t head = std::min(count, capacity_ - at);
        std::vector<float> samples(static_cast<std::size_t>(count));
        std::copy_n(ring_.get() + at, head, samples.data());
        std::copy_n(ring_.get(), count - head, samples.data() + head);
        return samples;
    }
} // namespace SushiDSP
