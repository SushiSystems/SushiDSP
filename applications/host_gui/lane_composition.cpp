/**************************************************************************/
/* lane_composition.cpp                                                   */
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
 * @file lane_composition.cpp
 * @brief Implements what is heard of a lane whose clips lie on top of each other.
 * @author Mustafa Garip & Sushi Systems
 */

#include "lane_composition.hpp"

#include <algorithm>
#include <optional>

namespace
{
    /// @brief Holds a stretch over which one clip is heard and nothing else.
    struct Span
    {
            std::uint64_t begin = 0; ///< Holds its first frame.
            std::uint64_t end = 0;   ///< Holds the frame after its last.
            std::size_t clip = 0;    ///< Holds the clip's index.
    };

    /// @brief Holds how far each side of a joint reaches into the other.
    struct Reach
    {
            std::uint64_t before = 0; ///< Holds how far the later clip starts before the joint.
            std::uint64_t after = 0;  ///< Holds how far the earlier clip runs past it.
    };

    /// @brief Returns the row chosen at a frame, or nullopt when the topmost is heard.
    std::optional<std::uint32_t> chosen_row(const LaneState& lane, std::uint64_t frame)
    {
        for (const HeardStretch& choice : lane.choices)
        {
            if (choice.begin_frame <= frame && frame < choice.end_frame)
            {
                return choice.layer;
            }
        }
        return std::nullopt;
    }

    /// @brief Returns the clip heard at a frame, or nullopt for silence.
    std::optional<std::size_t> heard_at(const LaneState& lane, std::uint64_t frame)
    {
        const std::optional<std::uint32_t> chosen = chosen_row(lane, frame);
        std::optional<std::size_t> best;
        const auto beats = [&lane, chosen](const ClipPlacement& clip, const ClipPlacement& other)
        {
            const bool clip_chosen = chosen.has_value() && clip.layer == *chosen;
            const bool other_chosen = chosen.has_value() && other.layer == *chosen;
            if (clip_chosen != other_chosen)
            {
                return clip_chosen;
            }
            return clip.layer != other.layer ? clip.layer > other.layer
                                             : clip.start_frame >= other.start_frame;
        };
        for (std::size_t index = 0; index < lane.clips.size(); ++index)
        {
            const ClipPlacement& clip = lane.clips[index];
            if (clip.start_frame <= frame && frame < clip_end(clip) &&
                (!best.has_value() || beats(clip, lane.clips[*best])))
            {
                best = index;
            }
        }
        return best;
    }

    /// @brief Lists every frame at which what is heard may change, in order.
    std::vector<std::uint64_t> turning_frames(const LaneState& lane)
    {
        std::vector<std::uint64_t> frames;
        for (const ClipPlacement& clip : lane.clips)
        {
            frames.push_back(clip.start_frame);
            frames.push_back(clip_end(clip));
        }
        for (const HeardStretch& choice : lane.choices)
        {
            frames.push_back(choice.begin_frame);
            frames.push_back(choice.end_frame);
        }
        std::sort(frames.begin(), frames.end());
        frames.erase(std::unique(frames.begin(), frames.end()), frames.end());
        return frames;
    }

    /// @brief Splits a lane into the stretches over which one clip is heard.
    std::vector<Span> spans_of(const LaneState& lane)
    {
        std::vector<Span> spans;
        const std::vector<std::uint64_t> frames = turning_frames(lane);
        for (std::size_t index = 0; index + 1 < frames.size(); ++index)
        {
            const std::optional<std::size_t> heard = heard_at(lane, frames[index]);
            if (!heard.has_value())
            {
                continue;
            }
            const bool goes_on = !spans.empty() && spans.back().clip == *heard &&
                                 spans.back().end == frames[index];
            if (goes_on)
            {
                spans.back().end = frames[index + 1];
            }
            else
            {
                spans.push_back({frames[index], frames[index + 1], *heard});
            }
        }
        return spans;
    }

    /// @brief Works out how far two neighbours reach into each other.
    /// @param room_before How far the joint may reach back.
    /// @param room_after How far it may reach on.
    Reach reach_of(const ClipPlacement& earlier, const ClipPlacement& later, std::uint64_t joint,
                   std::uint64_t room_before, std::uint64_t room_after)
    {
        const std::uint64_t more_of_earlier = std::min(clip_end(earlier) - joint, room_after);
        const std::uint64_t more_of_later = std::min(joint - later.start_frame, room_before);
        // Two clips dragged over each other fade across all they share.
        const bool dragged = earlier.layer == later.layer && later.start_frame == joint &&
                             clip_end(earlier) < clip_end(later);
        if (dragged)
        {
            return {0, more_of_earlier};
        }
        const std::uint64_t half = K_ROW_JOIN_FRAMES / 2;
        Reach reach{std::min(half, more_of_later), std::min(half, more_of_earlier)};
        reach.after = std::min(K_ROW_JOIN_FRAMES - reach.before, more_of_earlier);
        reach.before = std::min(K_ROW_JOIN_FRAMES - reach.after, more_of_later);
        return reach;
    }

    /// @brief Returns what is left of a fade some frames after its beginning.
    std::uint64_t left_of(std::uint64_t fade, std::uint64_t gone) noexcept
    {
        return fade > gone ? fade - gone : 0;
    }
} // namespace

std::vector<SoundingClip> sounding_clips(const LaneState& lane)
{
    const std::vector<Span> spans = spans_of(lane);
    std::vector<Reach> joints(spans.size());
    const auto touches = [&spans](std::size_t index)
    {
        return index > 0 && index < spans.size() && spans[index - 1].end == spans[index].begin;
    };
    // A stretch between two joints gives each of them half of itself, so three never sound at once.
    const auto room = [&spans, &touches](std::size_t index)
    {
        const std::uint64_t length = spans[index].end - spans[index].begin;
        return touches(index) && touches(index + 1) ? length / 2 : length;
    };
    for (std::size_t index = 1; index < spans.size(); ++index)
    {
        if (touches(index))
        {
            joints[index] = reach_of(lane.clips[spans[index - 1].clip],
                                     lane.clips[spans[index].clip], spans[index].begin,
                                     room(index - 1), room(index));
        }
    }
    std::vector<SoundingClip> sounding;
    for (std::size_t index = 0; index < spans.size(); ++index)
    {
        const ClipPlacement& clip = lane.clips[spans[index].clip];
        const std::uint64_t begin = spans[index].begin - joints[index].before;
        const std::uint64_t end =
            spans[index].end + (index + 1 < spans.size() ? joints[index + 1].after : 0);
        const std::uint64_t gone = begin - clip.start_frame;
        sounding.push_back({spans[index].clip, begin, clip.take_offset + gone, end - begin,
                            left_of(clip.fade_in_frames, gone),
                            left_of(clip.fade_out_frames, clip_end(clip) - end)});
    }
    return sounding;
}
