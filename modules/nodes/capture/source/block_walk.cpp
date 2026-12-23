/**************************************************************************/
/* block_walk.cpp                                                         */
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
 * @file block_walk.cpp
 * @brief Implements the walk over the stretches of the timeline a block of audio covers.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/capture/block_walk.hpp>

#include <algorithm>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the fraction bits of a 32.32 fixed-point count.
        constexpr std::uint64_t K_FRACTION_MASK = 0xFFFF'FFFFull;

        /// @brief Holds the distance from which a 32.32 count would overflow; no block is as long.
        constexpr std::uint64_t K_FAR = 1ull << 31;

        /// @brief Returns how many output frames cover a distance, at most a limit.
        std::uint32_t frames_over(std::uint64_t distance, std::uint64_t phase_q32,
                                  std::uint64_t speed_q32, std::uint32_t limit) noexcept
        {
            if (distance == 0)
            {
                return 0;
            }
            if (distance >= K_FAR || speed_q32 == 0)
            {
                return limit;
            }
            const std::uint64_t needed = ((distance << 32) - phase_q32 + speed_q32 - 1) / speed_q32;
            return needed >= limit ? limit : static_cast<std::uint32_t>(needed);
        }
    } // namespace

    std::uint32_t BlockRun::frames_to(std::uint64_t timeline_frame) const noexcept
    {
        return timeline_frame <= position
                   ? 0
                   : frames_over(timeline_frame - position, phase_q32, speed_q32, frames);
    }

    BlockWalk::BlockWalk(const Transport& transport, std::uint32_t frames) noexcept
        : BlockWalk(transport, frames, transport.speed_q32())
    {
    }

    BlockWalk::BlockWalk(const Transport& transport, std::uint32_t frames,
                         std::uint64_t speed_q32) noexcept
        : position_(transport.position_frames()), phase_q32_(transport.phase_q32()),
          speed_q32_(speed_q32), frames_(frames)
    {
        looping_ = transport.loop_snapshot(loop_begin_, loop_length_);
    }

    bool BlockWalk::next(BlockRun& run) noexcept
    {
        if (written_ >= frames_)
        {
            return false;
        }
        const std::uint64_t loop_end = loop_begin_ + loop_length_;
        std::uint32_t count = frames_ - written_;
        if (looping_ && position_ < loop_end)
        {
            // A run of no frame would never end, so the turn takes at least one.
            count = std::max(1u, frames_over(loop_end - position_, phase_q32_, speed_q32_, count));
        }
        const std::uint64_t covered = phase_q32_ + static_cast<std::uint64_t>(count) * speed_q32_;
        run = BlockRun{written_, count, position_, covered >> 32, phase_q32_, speed_q32_};
        written_ += count;
        phase_q32_ = covered & K_FRACTION_MASK;
        position_ += covered >> 32;
        if (looping_ && position_ >= loop_end)
        {
            position_ = loop_begin_ + (position_ - loop_begin_) % loop_length_;
        }
        return true;
    }
} // namespace SushiDSP
