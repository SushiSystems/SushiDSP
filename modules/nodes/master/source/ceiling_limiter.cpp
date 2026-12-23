/**************************************************************************/
/* ceiling_limiter.cpp                                                    */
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
 * @file ceiling_limiter.cpp
 * @brief Implements the limiter that keeps a mix under a ceiling.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/master/ceiling_limiter.hpp>

#include <algorithm>
#include <cmath>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the fixed-point value of a gain of one.
        constexpr double K_UNITY = 1073741824.0;
    } // namespace

    void CeilingLimiter::prepare(double sample_rate)
    {
        const auto frames =
            static_cast<std::size_t>(std::max(1L, std::lround(K_LOOK_AHEAD_SECONDS * sample_rate)));
        window_.assign(frames, 0u);
        // A peak between two samples needs the gain on both, hence the one gain more.
        asked_.assign(frames + 1u, Asked{});
        for (std::vector<float>& channel : delay_)
        {
            channel.assign(frames - 1u + TruePeak::K_DELAY, 0.0f);
        }
        release_step_ = 1.0 - std::exp(-1.0 / (K_RELEASE_SECONDS * sample_rate));
        reset();
    }

    void CeilingLimiter::set_ceiling_db(float decibels) noexcept
    {
        ceiling_.store(std::pow(10.0f, decibels / 20.0f), std::memory_order_relaxed);
    }

    std::uint32_t CeilingLimiter::latency_frames() const noexcept
    {
        return static_cast<std::uint32_t>(delay_[0].size());
    }

    void CeilingLimiter::reset() noexcept
    {
        for (std::uint32_t channel = 0; channel < K_CHANNELS; ++channel)
        {
            peaks_[channel].reset();
            std::fill(delay_[channel].begin(), delay_[channel].end(), 0.0f);
        }
        std::fill(window_.begin(), window_.end(), static_cast<std::uint32_t>(K_UNITY));
        window_sum_ = static_cast<std::uint64_t>(K_UNITY) * window_.size();
        asked_begin_ = 0;
        asked_count_ = 0;
        frame_ = 0;
        gain_ = 1.0;
    }

    double CeilingLimiter::lowest_asked(double gain) noexcept
    {
        const std::size_t size = asked_.size();
        while (asked_count_ > 0 && asked_[asked_begin_].frame + size <= frame_)
        {
            asked_begin_ = (asked_begin_ + 1) % size;
            --asked_count_;
        }
        while (asked_count_ > 0 && asked_[(asked_begin_ + asked_count_ - 1) % size].gain >= gain)
        {
            --asked_count_;
        }
        asked_[(asked_begin_ + asked_count_) % size] = {frame_, gain};
        ++asked_count_;
        return asked_[asked_begin_].gain;
    }

    float CeilingLimiter::averaged(double gain) noexcept
    {
        std::uint32_t& entry = window_[static_cast<std::size_t>(frame_ % window_.size())];
        window_sum_ -= entry;
        entry = static_cast<std::uint32_t>(gain * K_UNITY);
        window_sum_ += entry;
        return static_cast<float>(static_cast<double>(window_sum_) /
                                  (K_UNITY * static_cast<double>(window_.size())));
    }

    void CeilingLimiter::process(float* const* channels, std::uint32_t frames) noexcept
    {
        const double ceiling = ceiling_.load(std::memory_order_relaxed);
        float lowest = 1.0f;
        for (std::uint32_t frame = 0; frame < frames; ++frame)
        {
            const float peak = std::max(peaks_[0].push(channels[0][frame]),
                                        peaks_[1].push(channels[1][frame]));
            const double asked = peak > ceiling ? ceiling / peak : 1.0;
            gain_ += (1.0 - gain_) * release_step_;
            gain_ = std::min(gain_, lowest_asked(asked));
            const float gain = averaged(gain_);
            lowest = std::min(lowest, gain);

            const auto at = static_cast<std::size_t>(frame_ % delay_[0].size());
            for (std::uint32_t channel = 0; channel < K_CHANNELS; ++channel)
            {
                const float late = delay_[channel][at];
                delay_[channel][at] = channels[channel][frame];
                channels[channel][frame] = late * gain;
            }
            ++frame_;
        }
        if (lowest < reduction_.load(std::memory_order_relaxed))
        {
            reduction_.store(lowest, std::memory_order_relaxed);
        }
    }

    float CeilingLimiter::take_reduction() noexcept
    {
        return reduction_.exchange(1.0f, std::memory_order_relaxed);
    }
} // namespace SushiDSP
