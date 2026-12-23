/**************************************************************************/
/* clip_gesture.hpp                                                       */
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
 * @file clip_gesture.hpp
 * @brief Declares what a drag of a clip does to it.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>

#include "arrangement.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Names what of a clip the pointer holds.
    enum class ClipGrip : std::uint8_t
    {
        Body,    ///< The clip, which moves.
        Begin,   ///< Its first edge, which is trimmed.
        End,     ///< Its last edge, which is trimmed.
        FadeIn,  ///< The end of its fade in.
        FadeOut  ///< The beginning of its fade out.
    };

    /// @brief Finds what of a clip a point holds: the ends of the fades along its top, the edges
    /// down its sides, and the clip between them.
    /// @param clip The clip as it is drawn; the point lies inside.
    /// @param fade_in The drawn length of its fade in.
    /// @param fade_out The drawn length of its fade out.
    ClipGrip grip_at(const Rect& clip, float fade_in, float fade_out, Vec2 point) noexcept;

    /// @brief Holds a place on the lanes.
    struct LanePlace
    {
            std::uint64_t frame = 0; ///< Holds the timeline frame.
            std::size_t lane = 0;    ///< Holds the lane.
    };

    /// @brief Turns a drag that began on a clip into an edit. What it returns is shown while the
    /// drag lasts and taken over at its end.
    class ClipGesture
    {
        public:
            /// @brief Rounds a frame to what clips are laid against.
            using Snap = std::function<std::uint64_t(std::uint64_t)>;

            /// @param clip The clip's id.
            /// @param from Where the drag began.
            ClipGesture(std::uint64_t clip, ClipGrip grip, LanePlace from) noexcept;

            /// @brief Reads the clip's id.
            std::uint64_t clip() const noexcept;

            /// @brief Reads what is held.
            ClipGrip grip() const noexcept;

            /// @brief Works the edit out: a body moves every selected clip, an edge or a fade
            /// changes the held one alone. Edges and moves are rounded, fades are not.
            /// @param now The arrangement the drag began on.
            /// @param selection The clips a body moves.
            /// @param to Where the pointer is.
            /// @param take_frames How long the clip's take is; 0 when it is not known.
            /// @return The edited arrangement; now when it no longer holds the clip.
            Arrangement applied(const Arrangement& now, const ClipSelection& selection,
                                LanePlace to, const Snap& snap, std::uint64_t take_frames) const;

        private:
            std::uint64_t clip_;
            ClipGrip grip_;
            LanePlace from_;
    };
} // namespace ui
