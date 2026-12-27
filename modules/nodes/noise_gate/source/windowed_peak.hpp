/**************************************************************************/
/* windowed_peak.hpp                                                      */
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
 * @file windowed_peak.hpp
 * @brief Keeps the largest magnitude of the last 16 milliseconds.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/noise_gate/README.md
 */

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace SushiDSP::NoiseGateParts
{
    /// @brief The peak over 16 milliseconds, long enough to bridge a low string's period and gone
    /// the moment the window has passed, however loud it was.
    class WindowedPeak
    {
        public:
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            explicit WindowedPeak(double sample_rate)
                : slice_samples_(
                      std::max(1u, static_cast<std::uint32_t>(sample_rate * K_SLICE_SECONDS)))
            {
            }

            /// @brief Takes one magnitude and returns the window's largest.
            float process_sample(float magnitude)
            {
                slices_[slice_] = std::max(slices_[slice_], magnitude);
                const float peak = std::max(past_, slices_[slice_]);
                if (++filled_ == slice_samples_)
                {
                    filled_ = 0;
                    slice_ = (slice_ + 1) % K_SLICES;
                    slices_[slice_] = 0.0f;
                    past_ = *std::max_element(slices_.begin(), slices_.end());
                }
                return peak;
            }

            /// @brief Empties the window.
            void reset()
            {
                slices_.fill(0.0f);
                past_ = 0.0f;
                slice_ = 0;
                filled_ = 0;
            }

        private:
            /// @brief The window's slices of a millisecond each.
            static constexpr std::size_t K_SLICES = 16;
            static constexpr double K_SLICE_SECONDS = 0.001;

            /// @brief The largest magnitude of each slice, the one being filled included.
            std::array<float, K_SLICES> slices_{};

            /// @brief The largest of the slices already full.
            float past_ = 0.0f;

            /// @brief The slice being filled, its length and the samples in it.
            std::size_t slice_ = 0;
            std::uint32_t slice_samples_;
            std::uint32_t filled_ = 0;
    };
} // namespace SushiDSP::NoiseGateParts
