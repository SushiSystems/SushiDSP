/**************************************************************************/
/* track_timeline.hpp                                                     */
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
 * @file track_timeline.hpp
 * @brief Declares a clip and the sorted, immutable timeline that holds one lane's clips.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

#include <SushiDSP/nodes/capture/take.hpp>
#include <SushiDSP/nodes/capture/take_library.hpp>

namespace SushiDSP
{
    /// @brief Names how a fade rises.
    enum class FadeCurve : std::uint8_t
    {
        Linear,    ///< A straight line: two of them across one recording sum to it.
        EqualPower ///< A quarter sine: two of them across two recordings keep their power.
    };

    /// @brief Holds a fade at one edge of a clip.
    struct ClipFade
    {
            std::uint64_t frames = 0;            ///< Holds how long it lasts; 0 for none.
            FadeCurve curve = FadeCurve::Linear; ///< Holds how it rises.
    };

    /// @brief One run of a take placed on a lane: which take it reads, where on the timeline it
    /// lands, where in the take it starts, how much of it it plays and how loud.
    struct Clip
    {
            const Take* take; ///< Borrowed; owned by the TakeLibrary that built the timeline.
            std::uint64_t start_frame;   ///< Timeline frame the clip's first sample lands on.
            std::uint64_t take_offset;   ///< First take frame the clip plays.
            std::uint64_t length_frames; ///< How many take frames the clip plays.
            float gain = 1.0f;           ///< Linear gain of the whole clip.
            ClipFade fade_in{};          ///< Fade over the clip's first frames.
            ClipFade fade_out{};         ///< Fade over the clip's last frames.
    };

    static_assert(std::is_trivially_copyable<Clip>::value,
                  "A clip is read on the audio thread and must hold no refcount.");

    /// @brief Says what a lane's clips hold.
    enum class LaneSource : std::uint8_t
    {
        Dry,     ///< What was played, which a rig is still to run over.
        Rendered ///< What came out of a rig.
    };

    /// @brief Holds one lane's clips, sorted by start_frame and immutable once built. The control
    /// thread builds it and publishes it through an RtSwapSlot; the audio thread only reads it. The
    /// constructor retains each take a clip names and the destructor, which a slot's reclaim()
    /// calls, is the only place they are released.
    /// @see modules/nodes/capture/README.md, "Edges and cross-fades"
    class TrackTimeline
    {
        public:
            /// @brief How long the ramp at an edge that cuts into its take lasts: 5 ms at 48 kHz.
            static constexpr std::uint64_t K_FADE_FRAMES = 240;

            /// @brief Builds a lane from clips in any order, and retains every distinct take once.
            /// Two clips that overlap are faded across each other; an edge that cuts into its take
            /// gets a ramp of K_FADE_FRAMES unless the next clip plays on from it.
            /// @param library The owner of every take the clips name.
            /// @throw std::runtime_error when a clip lies inside another or three clips sound at
            /// once, naming two start frames.
            /// @pre Called on the control thread.
            TrackTimeline(TakeLibrary& library, const std::vector<Clip>& clips,
                          LaneSource source = LaneSource::Dry);

            /// @brief Releases every take the constructor retained.
            /// @pre Called on the control thread, from a lane slot's reclaim().
            ~TrackTimeline();

            TrackTimeline(const TrackTimeline&) = delete;
            TrackTimeline& operator=(const TrackTimeline&) = delete;

            /// @brief Reads what the clips hold.
            LaneSource source() const noexcept;

            /// @brief Returns how many clips the lane holds.
            std::size_t clip_count() const noexcept;

            /// @brief Returns one clip, in start_frame order, with the fades it plays.
            /// @pre index is below clip_count().
            const Clip& clip(std::size_t index) const noexcept;

            /// @brief Returns the first clip whose end is past a frame. Audio thread: a binary
            /// search, no allocation, no lock and no throw.
            /// @return An index into clip(), or clip_count() when no clip reaches past the frame.
            std::size_t first_clip_at_or_after(std::uint64_t frame) const noexcept;

            /// @brief Returns a clip's gain at one of its frames: its level times its fades.
            /// @param clip_frame How far into the clip the frame lies; one past it gives 0.
            static float gain_at(const Clip& clip, std::uint64_t clip_frame) noexcept;

            /// @brief Reports whether a run of a clip's frames touches neither of its fades.
            static bool is_flat(const Clip& clip, std::uint64_t clip_frame,
                                std::uint64_t count) noexcept;

        private:
            /// @brief Holds the lane's clips in start_frame order.
            std::vector<Clip> clips_;

            /// @brief Says what the clips hold.
            LaneSource source_;

            /// @brief Refers to the library holding every take the clips name.
            TakeLibrary& library_;

            /// @brief Holds each distinct take the constructor retained.
            std::vector<const Take*> retained_;
    };
} // namespace SushiDSP
