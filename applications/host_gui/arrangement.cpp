/**************************************************************************/
/* arrangement.cpp                                                        */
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
 * @file arrangement.cpp
 * @brief Implements the look-ups in an arrangement.
 * @author Mustafa Garip & Sushi Systems
 */

#include "arrangement.hpp"

#include <algorithm>

std::optional<ClipAddress> address_of(const Arrangement& arrangement, std::uint64_t id)
{
    for (std::size_t lane = 0; lane < arrangement.lanes.size(); ++lane)
    {
        const std::vector<ClipPlacement>& clips = arrangement.lanes[lane].clips;
        const auto found = std::find_if(clips.begin(), clips.end(),
                                        [id](const ClipPlacement& clip)
                                        {
                                            return clip.id == id;
                                        });
        if (found != clips.end())
        {
            return ClipAddress{lane, static_cast<std::size_t>(found - clips.begin())};
        }
    }
    return std::nullopt;
}

std::uint32_t layer_count(const LaneState& lane) noexcept
{
    std::uint32_t count = 1;
    for (const ClipPlacement& clip : lane.clips)
    {
        count = std::max(count, clip.layer + 1);
    }
    return count;
}

std::uint64_t arrangement_end(const Arrangement& arrangement) noexcept
{
    std::uint64_t end = 0;
    for (const LaneState& lane : arrangement.lanes)
    {
        for (const ClipPlacement& clip : lane.clips)
        {
            end = std::max(end, clip_end(clip));
        }
    }
    return end;
}
