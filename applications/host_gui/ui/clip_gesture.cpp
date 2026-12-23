/**************************************************************************/
/* clip_gesture.cpp                                                       */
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
 * @file clip_gesture.cpp
 * @brief Implements what a drag of a clip does to it.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/clip_gesture.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

#include "arrangement_edits.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the reach of a fade's end and the depth of the band it lies in.
        constexpr float K_FADE_REACH = 7.0f;
        constexpr float K_FADE_BAND = 14.0f;

        /// @brief Holds the widest an edge is to the pointer, and its share of a short clip.
        constexpr float K_EDGE_REACH = 7.0f;
        constexpr float K_EDGE_SHARE = 0.25f;

        /// @brief Moves a frame by a signed distance, no further back than the start.
        std::uint64_t moved(std::uint64_t frame, std::int64_t distance) noexcept
        {
            const std::int64_t at = static_cast<std::int64_t>(frame) + distance;
            return static_cast<std::uint64_t>(std::max<std::int64_t>(at, 0));
        }
    } // namespace

    ClipGrip grip_at(const Rect& clip, float fade_in, float fade_out, Vec2 point) noexcept
    {
        const float from_left = point.x - clip.x;
        const float from_right = clip.x + clip.w - point.x;
        // A clip too short for both fades and a body keeps the body.
        if (point.y - clip.y < K_FADE_BAND && clip.w > 4.0f * K_FADE_REACH)
        {
            if (std::fabs(from_left - fade_in) <= K_FADE_REACH)
            {
                return ClipGrip::FadeIn;
            }
            if (std::fabs(from_right - fade_out) <= K_FADE_REACH)
            {
                return ClipGrip::FadeOut;
            }
        }
        const float edge = std::min(K_EDGE_REACH, K_EDGE_SHARE * clip.w);
        return from_left <= edge ? ClipGrip::Begin
               : from_right <= edge ? ClipGrip::End
                                    : ClipGrip::Body;
    }

    ClipGesture::ClipGesture(std::uint64_t clip, ClipGrip grip, LanePlace from) noexcept
        : clip_(clip), grip_(grip), from_(from)
    {

    }

    std::uint64_t ClipGesture::clip() const noexcept
    {
        return clip_;
    }

    ClipGrip ClipGesture::grip() const noexcept
    {
        return grip_;
    }

    Arrangement ClipGesture::applied(const Arrangement& now, const ClipSelection& selection,
                                     LanePlace to, const Snap& snap,
                                     std::uint64_t take_frames) const
    {
        const std::optional<ClipAddress> address = address_of(now, clip_);
        if (!address.has_value())
        {
            return now;
        }
        const ClipPlacement& clip = now.lanes[address->lane].clips[address->index];
        const std::int64_t distance =
            static_cast<std::int64_t>(to.frame) - static_cast<std::int64_t>(from_.frame);
        switch (grip_)
        {
        case ClipGrip::Begin:
            return with_edge_at(now, clip_, ClipEdge::Begin,
                                snap(moved(clip.start_frame, distance)), take_frames);
        case ClipGrip::End:
            return with_edge_at(now, clip_, ClipEdge::End, snap(moved(clip_end(clip), distance)),
                                take_frames);
        case ClipGrip::FadeIn:
            return with_fade(now, clip_, ClipEdge::Begin, moved(clip.fade_in_frames, distance));
        case ClipGrip::FadeOut:
            return with_fade(now, clip_, ClipEdge::End, moved(clip.fade_out_frames, -distance));
        case ClipGrip::Body:
            break;
        }
        const std::uint64_t start = snap(moved(clip.start_frame, distance));
        return with_clips_moved(now, selection,
                                static_cast<std::int64_t>(start) -
                                    static_cast<std::int64_t>(clip.start_frame),
                                static_cast<std::ptrdiff_t>(to.lane) -
                                    static_cast<std::ptrdiff_t>(from_.lane));
    }
} // namespace ui
