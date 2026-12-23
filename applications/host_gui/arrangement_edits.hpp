/**************************************************************************/
/* arrangement_edits.hpp                                                  */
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
 * @file arrangement_edits.hpp
 * @brief Declares the edits of an arrangement, each of which gives a new one.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "arrangement.hpp"

/// @brief Names an edge of a clip.
enum class ClipEdge : std::uint8_t
{
    Begin, ///< The clip's first frame.
    End    ///< The clip's last frame.
};

/// @brief Holds clips that were copied, with their places relative to the first.
struct ClipBoard
{
        /// @brief Holds one copied clip.
        struct Entry
        {
                std::size_t lane = 0; ///< Holds how many lanes under the topmost it lay.
                ClipPlacement clip;   ///< Holds the clip, its start counted from the first.
        };

        std::vector<Entry> entries; ///< Holds the clips.
};

/// @brief Holds the shortest clip an edit leaves, in frames: 5 ms at 48 kHz.
inline constexpr std::uint64_t K_SHORTEST_CLIP_FRAMES = 240;

/// @brief Puts an arrangement read from a file in order: every clip gets an id, the clips of a
/// lane stand in the order they start, and no row between two others is empty.
Arrangement in_order(Arrangement arrangement);

/// @brief Puts a clip on a lane, over what is there: it lands on the topmost row it touches, where
/// it cross-fades, and on the first row of an empty stretch.
/// @pre lane is below arrangement.lanes.size().
Arrangement with_clip(const Arrangement& arrangement, std::size_t lane, ClipPlacement clip);

/// @brief Puts takes on a lane, each on a row of its own over what it covers, and makes them heard.
/// @pre lane is below arrangement.lanes.size().
Arrangement with_takes(const Arrangement& arrangement, std::size_t lane,
                       const std::vector<ClipPlacement>& takes);

/// @brief Moves clips along the timeline and across the lanes, as one group. The group stops at
/// frame 0 and at the first and the last lane. A take that lies on others keeps its row.
Arrangement with_clips_moved(const Arrangement& arrangement, const ClipSelection& selection,
                             std::int64_t frames, std::ptrdiff_t lanes);

/// @brief Drags an edge of a clip to a timeline frame, no further than its take reaches.
/// @param take_frames How long the clip's take is; 0 when it is not known, which holds the end.
Arrangement with_edge_at(const Arrangement& arrangement, std::uint64_t id, ClipEdge edge,
                         std::uint64_t frame, std::uint64_t take_frames);

/// @brief Gives an edge of a clip a fade, at most as long as the clip.
Arrangement with_fade(const Arrangement& arrangement, std::uint64_t id, ClipEdge edge,
                      std::uint64_t frames);

/// @brief Sets the level of clips, in decibels.
Arrangement with_level(const Arrangement& arrangement, const ClipSelection& selection,
                       float level_db);

/// @brief Cuts clips in two at a timeline frame. A clip the frame does not cross stays whole.
Arrangement with_split(const Arrangement& arrangement, const ClipSelection& selection,
                       std::uint64_t frame);

/// @brief Takes clips off their lanes.
Arrangement without_clips(const Arrangement& arrangement, const ClipSelection& selection);

/// @brief Copies clips.
ClipBoard copied_clips(const Arrangement& arrangement, const ClipSelection& selection);

/// @brief Puts copied clips on a lane and those under it, the first at a timeline frame. A clip
/// that would lie under the last lane is left out.
Arrangement with_pasted(const Arrangement& arrangement, const ClipBoard& board, std::size_t lane,
                        std::uint64_t frame);

/// @brief Repeats clips right after the last of them ends.
Arrangement with_duplicates(const Arrangement& arrangement, const ClipSelection& selection);

/// @brief Makes one row of a lane heard over a stretch.
/// @pre lane is below arrangement.lanes.size().
Arrangement with_choice(const Arrangement& arrangement, std::size_t lane, HeardStretch choice);

/// @brief Names the clips an edit added: those whose id the arrangement before did not reach.
ClipSelection clips_added(const Arrangement& before, const Arrangement& after);

/// @brief Names the clips of every lane a timeline frame crosses.
ClipSelection clips_at(const Arrangement& arrangement, std::uint64_t frame);
