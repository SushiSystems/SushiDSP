/**************************************************************************/
/* clip_boxes.hpp                                                         */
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
 * @file clip_boxes.hpp
 * @brief Declares where the clips of a lane are drawn.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "arrangement.hpp"
#include "ui/geometry.hpp"
#include "ui/lane_layout.hpp"
#include "ui/timeline_scale.hpp"

namespace ui
{
    /// @brief Holds a stretch of a clip as it is drawn.
    struct ClipBox
    {
            std::size_t clip = 0;          ///< Holds the clip's index on its lane.
            Rect rect{};                   ///< Holds where it is drawn, under the first lane's top.
            std::uint64_t take_offset = 0; ///< Holds the take frame at its left edge.
            bool has_begin = true;         ///< Marks the clip's own first edge as its left one.
            bool has_end = true;           ///< Marks the clip's own last edge as its right one.
    };

    /// @brief Holds the space between a lane's edge and its clips.
    inline constexpr float K_CLIP_MARGIN = 3.0f;

    /// @brief Lists what a lane plays, a box for every stretch that is heard.
    std::vector<ClipBox> heard_boxes(const LaneState& lane, const LaneRow& row,
                                     const TimelineScale& scale);

    /// @brief Lists every clip of a lane on its row of takes.
    /// @pre row.takes is the lane's count of layers.
    std::vector<ClipBox> take_boxes(const LaneState& lane, const LaneRow& row,
                                    const TimelineScale& scale);

    /// @brief Finds the box a point lies in, the last of them when two overlap.
    std::optional<ClipBox> box_at(const std::vector<ClipBox>& boxes, Vec2 point);
} // namespace ui
