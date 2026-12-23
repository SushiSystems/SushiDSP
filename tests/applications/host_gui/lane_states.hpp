/**************************************************************************/
/* lane_states.hpp                                                        */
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
 * @file lane_states.hpp
 * @brief Declares the arrangements the lane tests work on.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "arrangement.hpp"
#include "arrangement_edits.hpp"

namespace TestSupport
{
    /// @brief Builds a clip that plays a take from its beginning.
    /// @param path Names the take; a test names each clip by a take of its own.
    inline ClipPlacement clip_of(const std::string& path, std::uint64_t start, std::uint64_t length,
                                 std::uint32_t layer = 0)
    {
        ClipPlacement clip;
        clip.path = path;
        clip.start_frame = start;
        clip.length_frames = length;
        clip.layer = layer;
        return clip;
    }

    /// @brief Builds an arrangement of these lanes, its clips named.
    inline Arrangement arrangement_of(const std::vector<std::vector<ClipPlacement>>& lanes)
    {
        Arrangement arrangement;
        for (const std::vector<ClipPlacement>& clips : lanes)
        {
            arrangement.lanes.push_back({clips, {}});
        }
        return in_order(std::move(arrangement));
    }

    /// @brief Finds the first clip that plays a take.
    /// @return The clip, or a default-built one when no clip plays it.
    inline ClipPlacement clip_named(const Arrangement& arrangement, const std::string& path)
    {
        for (const LaneState& lane : arrangement.lanes)
        {
            for (const ClipPlacement& clip : lane.clips)
            {
                if (clip.path == path)
                {
                    return clip;
                }
            }
        }
        return {};
    }

    /// @brief Names the clips that play these takes.
    inline ClipSelection selection_of(const Arrangement& arrangement,
                                      const std::vector<std::string>& paths)
    {
        ClipSelection selection;
        for (const std::string& path : paths)
        {
            selection.insert(clip_named(arrangement, path).id);
        }
        return selection;
    }
} // namespace TestSupport
