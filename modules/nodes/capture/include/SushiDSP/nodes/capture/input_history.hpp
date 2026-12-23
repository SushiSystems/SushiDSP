/**************************************************************************/
/* input_history.hpp                                                      */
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
 * @file input_history.hpp
 * @brief Declares the memory of the last minutes a player's input was heard for.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace SushiDSP
{
    /// @brief Keeps the last stretch of one channel in memory, so what was played before anyone
    /// pressed Record can still be put on a lane. The audio thread writes without stopping and the
    /// control thread copies out of it.
    /// @see modules/nodes/capture/README.md, "The input's history"
    class InputHistory
    {
        public:
            /// @brief Holds the seconds of input kept beyond those offered: the time a copy has
            /// before the audio thread reaches what it reads.
            static constexpr double K_MARGIN_SECONDS = 2.0;

            /// @brief Allocates the memory: four bytes a sample.
            /// @param seconds How much input is offered.
            InputHistory(double sample_rate, double seconds);

            InputHistory(const InputHistory&) = delete;
            InputHistory& operator=(const InputHistory&) = delete;

            /// @brief Adds a block. Audio thread: allocates nothing, locks nothing.
            void write(const float* samples, std::uint32_t frames) noexcept;

            /// @brief Counts the frames written since the start, which is the frame the next block
            /// begins at. Either thread.
            std::uint64_t frames_heard() const noexcept;

            /// @brief Returns the oldest frame that can still be copied. Control thread.
            std::uint64_t oldest_frame() const noexcept;

            /// @brief Copies the frames from one on, up to the newest. Control thread; allocates.
            /// @param first The frame to start at; one that is gone is read as oldest_frame().
            /// @return The samples; empty when nothing newer is there.
            std::vector<float> copy_from(std::uint64_t first) const;

        private:
            /// @brief Holds how many frames are offered.
            std::uint64_t offered_;

            /// @brief Holds how many frames the ring takes.
            std::uint64_t capacity_;

            /// @brief Holds the samples, written before they are read and never cleared.
            std::unique_ptr<float[]> ring_;

            /// @brief Counts the frames written.
            std::atomic<std::uint64_t> written_{0};
    };
} // namespace SushiDSP
