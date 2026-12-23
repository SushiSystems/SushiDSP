/**************************************************************************/
/* roll_log.hpp                                                           */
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
 * @file roll_log.hpp
 * @brief Declares the record of which timeline frames a stream of audio was played against.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/nodes/capture/transport.hpp>

namespace SushiDSP
{
    /// @brief Holds one stretch of a stream over which the tape rolled without a jump.
    struct RolledRun
    {
            std::uint64_t stream_frame = 0;   ///< Holds the stream's frame the run starts at.
            std::uint64_t timeline_frame = 0; ///< Holds the timeline frame heard at that moment.
            std::uint64_t frames = 0;         ///< Holds how many stream frames the run lasts.
    };

    /// @brief Notes, block by block, where the tape stood while a stream of audio ran past, so a
    /// recording is cut into its passes afterwards. A turn of the loop, a seek and a lost block
    /// each begin a new run. The audio thread writes and the control thread reads.
    class RollLog
    {
        public:
            /// @brief Holds how many runs are kept; the oldest go first.
            static constexpr std::size_t K_CAPACITY = 4096;

            /// @brief Notes a block. Audio thread: allocates nothing, locks nothing.
            /// @param stream_frame The stream's frame of the block's first sample.
            /// @param transport The tape, before it advances over the block.
            void note(std::uint64_t stream_frame, const Transport& transport,
                      std::uint32_t frames) noexcept;

            /// @brief Forgets every run. Control thread.
            /// @pre No block is being noted.
            void clear() noexcept;

            /// @brief Reads the runs, oldest first. Control thread; allocates.
            std::vector<RolledRun> runs() const;

        private:
            /// @brief Holds one run as the two threads share it.
            struct Entry
            {
                    std::atomic<std::uint64_t> stream_frame{0};
                    std::atomic<std::uint64_t> timeline_frame{0};
                    std::atomic<std::uint64_t> frames{0};
            };

            static_assert(std::atomic<std::uint64_t>::is_always_lock_free,
                          "RollLog::note runs on the audio thread, which must never block");

            std::array<Entry, K_CAPACITY> entries_{};

            /// @brief Counts the runs begun since clear().
            std::atomic<std::uint64_t> count_{0};

            /// @brief Holds the stream's frame that would continue the last run. Audio thread only.
            std::uint64_t next_stream_frame_ = 0;

            /// @brief Holds the timeline frame that would continue the last run. Audio thread only.
            std::uint64_t next_timeline_frame_ = 0;
    };
} // namespace SushiDSP
