/**************************************************************************/
/* clip_boxes.cpp                                                         */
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
 * @file clip_boxes.cpp
 * @brief Implements where the clips of a lane are drawn.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/clip_boxes.hpp"

#include <algorithm>

#include "lane_composition.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the narrowest a clip is drawn, so that it can be seen and held.
        constexpr float K_LEAST_WIDTH = 3.0f;

        /// @brief Returns the rectangle of a stretch of the timeline between two heights.
        Rect rect_of(const TimelineScale& scale, std::uint64_t begin, std::uint64_t end, float top,
                     float height)
        {
            const float left = scale.x_of(begin);
            return {left, top + K_CLIP_MARGIN, std::max(scale.x_of(end) - left, K_LEAST_WIDTH),
                    height - 2.0f * K_CLIP_MARGIN};
        }
    } // namespace

    std::vector<ClipBox> heard_boxes(const LaneState& lane, const LaneRow& row,
                                     const TimelineScale& scale)
    {
        std::vector<ClipBox> boxes;
        for (const SoundingClip& heard : sounding_clips(lane))
        {
            const ClipPlacement& clip = lane.clips[heard.clip];
            const std::uint64_t end = heard.start_frame + heard.length_frames;
            boxes.push_back({heard.clip,
                             rect_of(scale, heard.start_frame, end, row.top, row.clip_height),
                             heard.take_offset, heard.start_frame == clip.start_frame,
                             end == clip_end(clip)});
        }
        return boxes;
    }

    std::vector<ClipBox> take_boxes(const LaneState& lane, const LaneRow& row,
                                    const TimelineScale& scale)
    {
        std::vector<ClipBox> boxes;
        for (std::size_t index = 0; index < lane.clips.size(); ++index)
        {
            const ClipPlacement& clip = lane.clips[index];
            if (clip.layer < row.takes)
            {
                boxes.push_back({index,
                                 rect_of(scale, clip.start_frame, clip_end(clip),
                                         take_top(row, clip.layer), K_TAKE_HEIGHT),
                                 clip.take_offset, true, true});
            }
        }
        return boxes;
    }

    std::optional<ClipBox> box_at(const std::vector<ClipBox>& boxes, Vec2 point)
    {
        const auto found = std::find_if(boxes.rbegin(), boxes.rend(),
                                        [point](const ClipBox& box)
                                        {
                                            return box.rect.holds(point);
                                        });
        return found != boxes.rend() ? std::optional<ClipBox>(*found) : std::nullopt;
    }
} // namespace ui
