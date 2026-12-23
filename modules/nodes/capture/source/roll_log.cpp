/**************************************************************************/
/* roll_log.cpp                                                           */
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
 * @file roll_log.cpp
 * @brief Implements the record of which timeline frames a stream was played against.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/nodes/capture/roll_log.hpp>

#include <algorithm>

#include <SushiDSP/nodes/capture/block_walk.hpp>

namespace SushiDSP
{
    void RollLog::note(std::uint64_t stream_frame, const Transport& transport,
                       std::uint32_t frames) noexcept
    {
        BlockWalk walk(transport, frames);
        BlockRun run;
        while (walk.next(run))
        {
            const std::uint64_t count = count_.load(std::memory_order_relaxed);
            const std::uint64_t at = stream_frame + run.offset;
            const bool continues =
                count > 0 && at == next_stream_frame_ && run.position == next_timeline_frame_;
            if (continues)
            {
                entries_[(count - 1) % K_CAPACITY].frames.fetch_add(run.frames,
                                                                    std::memory_order_release);
            }
            else
            {
                Entry& entry = entries_[count % K_CAPACITY];
                entry.stream_frame.store(at, std::memory_order_relaxed);
                entry.timeline_frame.store(run.position, std::memory_order_relaxed);
                entry.frames.store(run.frames, std::memory_order_relaxed);
                count_.store(count + 1, std::memory_order_release);
            }
            next_stream_frame_ = at + run.frames;
            next_timeline_frame_ = run.position + run.distance;
        }
    }

    void RollLog::clear() noexcept
    {
        count_.store(0, std::memory_order_release);
        next_stream_frame_ = 0;
        next_timeline_frame_ = 0;
    }

    std::vector<RolledRun> RollLog::runs() const
    {
        const std::uint64_t count = count_.load(std::memory_order_acquire);
        // The oldest entry of a full log may be the one being replaced, so it is left out.
        const std::uint64_t kept = std::min<std::uint64_t>(count, K_CAPACITY - 1);
        std::vector<RolledRun> runs;
        runs.reserve(static_cast<std::size_t>(kept));
        for (std::uint64_t index = count - kept; index < count; ++index)
        {
            const Entry& entry = entries_[index % K_CAPACITY];
            runs.push_back({entry.stream_frame.load(std::memory_order_relaxed),
                            entry.timeline_frame.load(std::memory_order_relaxed),
                            entry.frames.load(std::memory_order_acquire)});
        }
        return runs;
    }
} // namespace SushiDSP
