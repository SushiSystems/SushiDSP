/**************************************************************************/
/* gain_ramp.hpp                                                          */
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
 * @file gain_ramp.hpp
 * @brief Declares a level that one thread sets and the audio thread applies without a step.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <atomic>
#include <cstdint>

/// @brief Applies a gain to blocks of audio and slides to a new one over a block.
class GainRamp
{
    public:
        /// @brief Sets the gain to slide to; any thread.
        /// @param gain The linear gain.
        void set(float gain) noexcept
        {
            target_.store(gain, std::memory_order_relaxed);
        }

        /// @brief Takes the gain at once, before anything was heard. Audio thread only.
        void jump() noexcept
        {
            current_ = target_.load(std::memory_order_relaxed);
        }

        /// @brief Applies the gain in place. Audio thread only: allocates nothing, never waits.
        /// @param channels The buffers, each of frames samples.
        void apply(float* const* channels, std::uint32_t channel_count,
                   std::uint32_t frames) noexcept
        {
            const float target = target_.load(std::memory_order_relaxed);
            if (frames == 0 || (target == 1.0f && current_ == 1.0f))
            {
                return;
            }
            const float step = (target - current_) / static_cast<float>(frames);
            for (std::uint32_t channel = 0; channel < channel_count; ++channel)
            {
                float gain = current_;
                for (std::uint32_t frame = 0; frame < frames; ++frame)
                {
                    gain += step;
                    channels[channel][frame] *= gain;
                }
            }
            current_ = target;
        }

    private:
        static_assert(std::atomic<float>::is_always_lock_free,
                      "GainRamp::apply runs on the audio thread, which must never block");

        std::atomic<float> target_{1.0f};
        float current_ = 1.0f;
};
