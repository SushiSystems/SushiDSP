/**************************************************************************/
/* arrangement.hpp                                                        */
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
 * @file arrangement.hpp
 * @brief Declares the clips and the takes the lanes of a session hold.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <vector>

/// @brief Names one run of a take on a lane.
struct ClipPlacement
{
        std::string path;                 ///< Holds the file the clip's take was read from.
        std::uint64_t start_frame = 0;    ///< Holds the timeline frame of the clip's first sample.
        std::uint64_t take_offset = 0;    ///< Holds the first take frame the clip plays.
        std::uint64_t length_frames = 0;  ///< Holds how many frames it plays; 0 for all there are.
        float level_db = 0.0f;            ///< Holds the clip's level, in decibels.
        std::uint64_t fade_in_frames = 0; ///< Holds how long the clip fades in.
        std::uint64_t fade_out_frames = 0; ///< Holds how long the clip fades out.
        std::uint32_t layer = 0;          ///< Holds the clip's row; a higher one covers a lower.
        std::uint64_t id = 0;             ///< Names the clip while the program runs; not saved.
};

/// @brief Returns the timeline frame a clip ends at.
inline std::uint64_t clip_end(const ClipPlacement& clip) noexcept
{
    return clip.start_frame + clip.length_frames;
}

/// @brief Holds a stretch of a lane over which one row is heard instead of the topmost.
struct HeardStretch
{
        std::uint64_t begin_frame = 0; ///< Holds the first frame of the stretch.
        std::uint64_t end_frame = 0;   ///< Holds the frame after its last.
        std::uint32_t layer = 0;       ///< Holds the row that is heard.
};

/// @brief Holds what one lane plays.
struct LaneState
{
        std::vector<ClipPlacement> clips;  ///< Holds the clips, in the order they start.
        std::vector<HeardStretch> choices; ///< Holds the chosen stretches, in order, apart.
};

/// @brief Holds what every lane plays. A step of undo is one of these.
struct Arrangement
{
        std::vector<LaneState> lanes;   ///< Holds the lanes, from the top.
        std::uint64_t next_clip_id = 1; ///< Holds the name the next new clip gets.
};

/// @brief Names clips by ClipPlacement::id.
using ClipSelection = std::set<std::uint64_t>;

/// @brief Says where a clip stands in an arrangement.
struct ClipAddress
{
        std::size_t lane = 0;  ///< Holds the lane.
        std::size_t index = 0; ///< Holds the clip's index on it.
};

/// @brief Finds a clip by its id.
std::optional<ClipAddress> address_of(const Arrangement& arrangement, std::uint64_t id);

/// @brief Counts the rows a lane's clips lie on; 1 for an empty lane.
std::uint32_t layer_count(const LaneState& lane) noexcept;

/// @brief Returns the frame the last clip of an arrangement ends at; 0 without a clip.
std::uint64_t arrangement_end(const Arrangement& arrangement) noexcept;
