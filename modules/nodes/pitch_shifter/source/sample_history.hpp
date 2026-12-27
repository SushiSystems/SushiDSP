/**************************************************************************/
/* sample_history.hpp                                                     */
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
 * @file sample_history.hpp
 * @brief Defines the ring that keeps the last samples contiguous in memory.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace SushiDSP::PitchShifterParts
{
    /// @brief Keeps the last samples of a signal, each stored twice so that any span of them is
    /// one array. Samples are numbered from the first one written; those before it are silent.
    class SampleHistory
    {
        public:
            /// @param span The longest span at() is read over, in samples. Control thread only.
            explicit SampleHistory(std::size_t span)
            {
                while (size_ < span)
                {
                    size_ *= 2;
                }
                samples_.assign(2 * size_, 0.0f);
                written_ = size_;
            }

            /// @brief Appends one sample.
            void push(float sample)
            {
                const std::size_t slot = static_cast<std::size_t>(written_) & (size_ - 1);
                samples_[slot] = sample;
                samples_[slot + size_] = sample;
                ++written_;
            }

            /// @brief Returns how many samples stand before the next one, the silent ones included.
            [[nodiscard]] std::uint64_t written() const
            {
                return written_;
            }

            /// @brief Returns the array that starts at one sample.
            /// @param index The sample's number, no more than the span before written().
            [[nodiscard]] const float* at(std::uint64_t index) const
            {
                return samples_.data() + (static_cast<std::size_t>(index) & (size_ - 1));
            }

            /// @brief Silences the ring.
            void reset()
            {
                samples_.assign(samples_.size(), 0.0f);
                written_ = size_;
            }

        private:
            /// @brief The ring's length, a power of two.
            std::size_t size_ = 1;

            /// @brief The ring, twice over.
            std::vector<float> samples_;

            /// @brief The number the next sample gets.
            std::uint64_t written_ = 0;
    };
} // namespace SushiDSP::PitchShifterParts
