/**************************************************************************/
/* recorded_takes.cpp                                                     */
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
 * @file recorded_takes.cpp
 * @brief Implements how the passes of a recording become clips.
 * @author Mustafa Garip & Sushi Systems
 */

#include "recorded_takes.hpp"

#include <algorithm>
#include <cmath>

namespace
{
    /// @brief Holds the level above which a sample counts as played: -54 dBFS.
    constexpr float K_SOUND_LEVEL = 2.0e-3f;

    /// @brief Keeps the part of a clip that lies in a stretch; its length is 0 when none does.
    void trim_to(ClipPlacement& clip, const TimelineStretch& stretch)
    {
        const std::uint64_t begin = std::max(clip.start_frame, stretch.begin_frame);
        const std::uint64_t end = std::min(clip_end(clip), stretch.end_frame);
        clip.take_offset += begin - clip.start_frame;
        clip.start_frame = begin;
        clip.length_frames = end > begin ? end - begin : 0;
    }
} // namespace

std::vector<ClipPlacement> takes_of(const std::vector<SushiDSP::RolledRun>& runs,
                                    const TakeCut& cut, const std::string& path)
{
    std::vector<ClipPlacement> takes;
    for (const SushiDSP::RolledRun& run : runs)
    {
        ClipPlacement take;
        take.path = path;
        take.start_frame = run.timeline_frame;
        take.take_offset = run.stream_frame + cut.latency_frames;
        const std::uint64_t left =
            cut.file_frames > take.take_offset ? cut.file_frames - take.take_offset : 0;
        take.length_frames = std::min(run.frames, left);
        if (cut.punch.has_value())
        {
            trim_to(take, *cut.punch);
        }
        // Stop is pressed a little after the loop turned; that rest is no pass.
        const bool is_rest = !takes.empty() && take.length_frames < cut.shortest_pass;
        if (take.length_frames > 0 && !is_rest)
        {
            takes.push_back(take);
        }
    }
    return takes;
}

std::vector<SushiDSP::RolledRun> last_roll(const std::vector<SushiDSP::RolledRun>& runs)
{
    std::size_t first = runs.empty() ? 0 : runs.size() - 1;
    while (first > 0 &&
           runs[first - 1].stream_frame + runs[first - 1].frames == runs[first].stream_frame)
    {
        --first;
    }
    return {runs.begin() + static_cast<std::ptrdiff_t>(first), runs.end()};
}

std::size_t first_sound(const std::vector<float>& samples, std::size_t lead) noexcept
{
    const auto found = std::find_if(samples.begin(), samples.end(),
                                    [](float sample)
                                    {
                                        return std::fabs(sample) > K_SOUND_LEVEL;
                                    });
    const auto frame = static_cast<std::size_t>(found - samples.begin());
    return found == samples.end() ? samples.size() : frame - std::min(frame, lead);
}
