/**************************************************************************/
/* count_in.hpp                                                           */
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
 * @file count_in.hpp
 * @brief Declares the bars of click that run before the tape does.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <atomic>
#include <cstdint>

#include <SushiDSP/nodes/capture/metronome.hpp>
#include <SushiDSP/nodes/capture/musical_clock.hpp>
#include <SushiDSP/nodes/capture/transport.hpp>

namespace SushiDSP
{
    /// @brief Clicks a number of bars while the tape stands still, and says on which sample of
    /// which block it ends, so a recording begins exactly one beat after the last click.
    class CountIn
    {
        public:
            /// @brief Builds the click at a rate.
            explicit CountIn(double sample_rate);

            /// @brief Begins to count. Control thread.
            /// @param bars How many bars; 0 counts nothing.
            /// @param clock The tempo and the meter.
            /// @param speed The playback speed the tape will roll at.
            /// @param level The click's linear gain.
            /// @pre counting() was false for at least one block.
            void start(std::uint32_t bars, const MusicalClock& clock, double speed,
                       float level) noexcept;

            /// @brief Ends the count at once. Control thread.
            void cancel() noexcept;

            /// @brief Reports whether the count runs. Either thread.
            bool counting() const noexcept;

            /// @brief Counts the beats left, the one being heard included; 0 when nothing counts.
            std::uint32_t beats_left(const MusicalClock& clock) const noexcept;

            /// @brief Counts the frames of the next block that belong to the count. Audio thread.
            std::uint32_t frames_due(std::uint32_t frames) const noexcept;

            /// @brief Adds the click to a block. Audio thread: allocates nothing, locks nothing.
            /// @return How many frames of the block belong to the count; the tape rolls after them.
            std::uint32_t process(float* const* outputs, std::uint32_t channels,
                                  std::uint32_t frames, const MusicalClock& clock) noexcept;

        private:
            /// @brief Renders the click.
            Metronome click_;

            /// @brief Runs from zero while the count does.
            Transport counter_;

            /// @brief Counts the output frames the count still lasts.
            std::atomic<std::uint64_t> frames_left_{0};
    };
} // namespace SushiDSP
