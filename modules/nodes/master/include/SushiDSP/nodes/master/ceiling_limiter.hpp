/**************************************************************************/
/* ceiling_limiter.hpp                                                    */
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
 * @file ceiling_limiter.hpp
 * @brief Declares the limiter that keeps a mix under a ceiling.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/nodes/master/true_peak.hpp>

namespace SushiDSP
{
    /// @brief Turns a stereo mix down before a peak arrives, so that its true peak stays under a
    /// ceiling. Both channels take the same gain. A mix that stays under the ceiling passes
    /// unchanged, late by latency_frames().
    /// @see modules/nodes/master/README.md, "The ceiling"
    class CeilingLimiter
    {
        public:
            /// @brief Counts the channels.
            static constexpr std::uint32_t K_CHANNELS = 2;

            /// @brief Holds how long the gain takes to come down, in seconds.
            static constexpr double K_LOOK_AHEAD_SECONDS = 0.001;

            /// @brief Holds the time constant the gain comes back with, in seconds.
            static constexpr double K_RELEASE_SECONDS = 0.08;

            /// @brief Sizes the limiter for a rate; allocates. Control thread.
            void prepare(double sample_rate);

            /// @brief Sets the ceiling, in decibels of the true peak. Any thread.
            void set_ceiling_db(float decibels) noexcept;

            /// @brief Counts the frames the limiter holds the mix back.
            std::uint32_t latency_frames() const noexcept;

            /// @brief Limits a block in place. Audio thread: allocates nothing, locks nothing.
            /// @param channels K_CHANNELS buffers of frames samples.
            /// @pre prepare() has run.
            void process(float* const* channels, std::uint32_t frames) noexcept;

            /// @brief Returns the lowest gain applied since the last call, linear, and starts over.
            /// Control thread.
            float take_reduction() noexcept;

            /// @brief Silences the delay and lets the gain up. No block may be processed meanwhile.
            void reset() noexcept;

        private:
            static_assert(std::atomic<float>::is_always_lock_free,
                          "CeilingLimiter::process runs on the audio thread, which must not block");

            /// @brief Holds a gain with the frame it was asked at.
            struct Asked
            {
                    std::uint64_t frame = 0; ///< Holds the frame.
                    double gain = 1.0;       ///< Holds the gain.
            };

            /// @brief Returns the lowest gain asked for within the look-ahead.
            double lowest_asked(double gain) noexcept;

            /// @brief Returns the gain averaged over the look-ahead, in exact fixed point.
            float averaged(double gain) noexcept;

            std::array<TruePeak, K_CHANNELS> peaks_;

            /// @brief Holds the mix until its gain is known, one ring a channel.
            std::array<std::vector<float>, K_CHANNELS> delay_;

            /// @brief Holds the gains that may still be the lowest, rising from the front.
            std::vector<Asked> asked_;
            std::size_t asked_begin_ = 0;
            std::size_t asked_count_ = 0;

            /// @brief Holds the gains being averaged.
            std::vector<std::uint32_t> window_;
            std::uint64_t window_sum_ = 0;

            std::uint64_t frame_ = 0;
            double gain_ = 1.0;
            double release_step_ = 1.0;

            std::atomic<float> ceiling_{0.891251f};
            std::atomic<float> reduction_{1.0f};
    };
} // namespace SushiDSP
