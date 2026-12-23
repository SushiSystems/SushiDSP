/**************************************************************************/
/* block_walk.hpp                                                         */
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
 * @file block_walk.hpp
 * @brief Declares the walk over the stretches of the timeline a block of audio covers.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include <SushiDSP/nodes/capture/transport.hpp>

namespace SushiDSP
{
    /// @brief Holds one stretch of a block over which the timeline runs on without a jump.
    struct BlockRun
    {
            std::uint32_t offset = 0;    ///< Holds the first output frame of the run.
            std::uint32_t frames = 0;    ///< Holds how many output frames the run covers.
            std::uint64_t position = 0;  ///< Holds the timeline frame of the first output frame.
            std::uint64_t distance = 0;  ///< Holds how many timeline frames the run covers.
            std::uint64_t phase_q32 = 0; ///< Holds the fraction of a frame the run starts with.
            std::uint64_t speed_q32 = 0; ///< Holds the timeline frames per output frame.

            /// @brief Returns how many output frames after the run's first one a timeline frame is
            /// reached: 0 for a frame at or before position, frames for one past the run.
            std::uint32_t frames_to(std::uint64_t timeline_frame) const noexcept;
    };

    /// @brief Splits a block into the runs a transport plays it as, turning at the loop's end the
    /// way Transport::advance() does. Audio thread: allocates nothing, locks nothing.
    class BlockWalk
    {
        public:
            /// @brief Starts at the transport's position and speed.
            BlockWalk(const Transport& transport, std::uint32_t frames) noexcept;

            /// @brief Starts at the transport's position and another speed than its own.
            BlockWalk(const Transport& transport, std::uint32_t frames,
                      std::uint64_t speed_q32) noexcept;

            /// @brief Moves on to the next run.
            /// @param run Receives the run; left as it is at the block's end.
            /// @return False once the block is covered.
            bool next(BlockRun& run) noexcept;

        private:
            std::uint64_t position_;
            std::uint64_t phase_q32_;
            std::uint64_t speed_q32_;
            std::uint64_t loop_begin_ = 0;
            std::uint64_t loop_length_ = 0;
            std::uint32_t written_ = 0;
            std::uint32_t frames_;
            bool looping_ = false;
    };
} // namespace SushiDSP
