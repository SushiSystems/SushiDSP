/**************************************************************************/
/* track_timeline.cpp                                                     */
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
 * @file track_timeline.cpp
 * @brief Implements the construction, the fades and the lookup of one lane's clips.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/capture/track_timeline.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace SushiDSP
{
    namespace
    {
        constexpr float K_HALF_PI = 1.57079632679489661923f;

        /// @brief Returns the timeline frame a clip ends at.
        std::uint64_t end_of(const Clip& clip) noexcept
        {
            return clip.start_frame + clip.length_frames;
        }

        /// @brief Refuses a pair of clips, naming both start frames.
        void refuse(const Clip& first, const Clip& second, const char* why)
        {
            throw std::runtime_error("clips at start frames " + std::to_string(first.start_frame) +
                                     " and " + std::to_string(second.start_frame) + " " + why);
        }

        /// @brief Refuses clips that lie inside one another and three that sound at once.
        void check_order(const std::vector<Clip>& clips)
        {
            for (std::size_t index = 1; index < clips.size(); ++index)
            {
                const Clip& before = clips[index - 1];
                const Clip& clip = clips[index];
                if (end_of(before) > clip.start_frame &&
                    (end_of(before) >= end_of(clip) || before.start_frame == clip.start_frame))
                {
                    refuse(before, clip, "lie inside one another");
                }
                if (index >= 2 && end_of(clips[index - 2]) > clip.start_frame)
                {
                    refuse(clips[index - 2], clip, "sound together with a third");
                }
            }
        }

        /// @brief Reports whether two clips read one take at one alignment, so that both would
        /// play the same sample at the same moment.
        bool are_aligned(const Clip& before, const Clip& clip) noexcept
        {
            return before.take == clip.take && before.gain == clip.gain &&
                   clip.take_offset + before.start_frame == before.take_offset + clip.start_frame;
        }

        /// @brief Returns how long the ramp at a cut edge of a clip lasts.
        std::uint64_t ramp_of(const Clip& clip) noexcept
        {
            return std::min(TrackTimeline::K_FADE_FRAMES, clip.length_frames / 2u);
        }

        /// @brief Lengthens a fade to a number of frames, and gives it a curve when it grew.
        void lengthen(ClipFade& fade, std::uint64_t frames, FadeCurve curve) noexcept
        {
            if (fade.frames < frames)
            {
                fade = {frames, curve};
            }
        }

        /// @brief Fades overlapping neighbours across each other and ramps the edges that cut
        /// into their take.
        void shape_edges(std::vector<Clip>& clips)
        {
            // Tells whether the clip before runs into the one at hand.
            bool joined = false;
            for (std::size_t index = 0; index < clips.size(); ++index)
            {
                Clip& clip = clips[index];
                Clip* const after = index + 1 < clips.size() ? &clips[index + 1] : nullptr;
                const bool aligned = after != nullptr && are_aligned(clip, *after);
                const bool overlaps = after != nullptr && end_of(clip) > after->start_frame;
                const bool plays_on = aligned && end_of(clip) == after->start_frame;
                if (overlaps)
                {
                    const std::uint64_t shared = end_of(clip) - after->start_frame;
                    const FadeCurve curve = aligned ? FadeCurve::Linear : FadeCurve::EqualPower;
                    lengthen(clip.fade_out, std::max(shared, ramp_of(clip)), curve);
                    lengthen(after->fade_in, std::max(shared, ramp_of(*after)), curve);
                }
                const std::uint64_t take_frames =
                    clip.take != nullptr ? static_cast<std::uint64_t>(clip.take->frames()) : 0u;
                if (clip.take_offset + clip.length_frames < take_frames && !overlaps && !plays_on)
                {
                    lengthen(clip.fade_out, ramp_of(clip), FadeCurve::Linear);
                }
                if (clip.take_offset > 0 && !joined)
                {
                    lengthen(clip.fade_in, ramp_of(clip), FadeCurve::Linear);
                }
                joined = overlaps || plays_on;
            }
        }

        /// @brief Returns how far a fade has risen after some of its frames.
        float risen(const ClipFade& fade, std::uint64_t frames) noexcept
        {
            if (frames >= fade.frames)
            {
                return 1.0f;
            }
            const float part = static_cast<float>(frames) / static_cast<float>(fade.frames);
            return fade.curve == FadeCurve::Linear ? part : std::sin(K_HALF_PI * part);
        }
    } // namespace

    TrackTimeline::TrackTimeline(TakeLibrary& library, const std::vector<Clip>& clips,
                                 LaneSource source)
        : clips_(clips), source_(source), library_(library)
    {
        std::stable_sort(clips_.begin(), clips_.end(),
                         [](const Clip& left, const Clip& right)
                         {
                             return left.start_frame < right.start_frame;
                         });
        check_order(clips_);
        shape_edges(clips_);
        for (const Clip& clip : clips_)
        {
            if (clip.take != nullptr &&
                std::find(retained_.begin(), retained_.end(), clip.take) == retained_.end())
            {
                retained_.push_back(clip.take);
            }
        }
        for (const Take* take : retained_)
        {
            library_.retain(take);
        }
    }

    TrackTimeline::~TrackTimeline()
    {
        for (const Take* take : retained_)
        {
            library_.release(take);
        }
    }

    LaneSource TrackTimeline::source() const noexcept
    {
        return source_;
    }

    std::size_t TrackTimeline::clip_count() const noexcept
    {
        return clips_.size();
    }

    const Clip& TrackTimeline::clip(std::size_t index) const noexcept
    {
        return clips_[index];
    }

    std::size_t TrackTimeline::first_clip_at_or_after(std::uint64_t frame) const noexcept
    {
        const auto found = std::partition_point(clips_.begin(), clips_.end(),
                                                [frame](const Clip& clip)
                                                {
                                                    return end_of(clip) <= frame;
                                                });
        return static_cast<std::size_t>(found - clips_.begin());
    }

    float TrackTimeline::gain_at(const Clip& clip, std::uint64_t clip_frame) noexcept
    {
        if (clip_frame >= clip.length_frames)
        {
            return 0.0f;
        }
        return clip.gain * risen(clip.fade_in, clip_frame) *
               risen(clip.fade_out, clip.length_frames - clip_frame);
    }

    bool TrackTimeline::is_flat(const Clip& clip, std::uint64_t clip_frame,
                                std::uint64_t count) noexcept
    {
        return clip_frame >= clip.fade_in.frames &&
               clip_frame + count + clip.fade_out.frames <= clip.length_frames + 1u;
    }
} // namespace SushiDSP
