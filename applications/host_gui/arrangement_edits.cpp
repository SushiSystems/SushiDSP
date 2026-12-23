/**************************************************************************/
/* arrangement_edits.cpp                                                  */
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
 * @file arrangement_edits.cpp
 * @brief Implements the edits of an arrangement.
 * @author Mustafa Garip & Sushi Systems
 */

#include "arrangement_edits.hpp"

#include <algorithm>
#include <limits>
#include <optional>
#include <utility>

namespace
{
    /// @brief Reports whether two clips share a frame.
    bool overlap(const ClipPlacement& left, const ClipPlacement& right) noexcept
    {
        return left.start_frame < clip_end(right) && right.start_frame < clip_end(left);
    }

    /// @brief Returns the topmost row the clips under one lie on, or nullopt when none is under it.
    std::optional<std::uint32_t> top_row_under(const LaneState& lane, const ClipPlacement& clip)
    {
        std::optional<std::uint32_t> top;
        for (const ClipPlacement& other : lane.clips)
        {
            if (other.id != clip.id && overlap(other, clip))
            {
                top = std::max(top.value_or(0), other.layer);
            }
        }
        return top;
    }

    /// @brief Reports whether a clip lies on or under one of another row.
    bool is_stacked(const LaneState& lane, const ClipPlacement& clip)
    {
        return std::any_of(lane.clips.begin(), lane.clips.end(),
                           [&clip](const ClipPlacement& other)
                           {
                               return other.layer != clip.layer && overlap(other, clip);
                           });
    }

    /// @brief Takes a stretch out of a lane's choices.
    void clear_choices(LaneState& lane, std::uint64_t begin, std::uint64_t end)
    {
        std::vector<HeardStretch> kept;
        for (const HeardStretch& choice : lane.choices)
        {
            if (choice.begin_frame < std::min(choice.end_frame, begin))
            {
                kept.push_back({choice.begin_frame, std::min(choice.end_frame, begin),
                                choice.layer});
            }
            if (std::max(choice.begin_frame, end) < choice.end_frame)
            {
                kept.push_back({std::max(choice.begin_frame, end), choice.end_frame,
                                choice.layer});
            }
        }
        lane.choices = std::move(kept);
    }

    /// @brief Closes the empty rows of a lane, puts its clips in order and drops the choices that
    /// name a row without a clip.
    void tidy(LaneState& lane)
    {
        std::stable_sort(lane.clips.begin(), lane.clips.end(),
                         [](const ClipPlacement& left, const ClipPlacement& right)
                         {
                             return left.start_frame < right.start_frame;
                         });
        std::set<std::uint32_t> used;
        for (const ClipPlacement& clip : lane.clips)
        {
            used.insert(clip.layer);
        }
        const auto row_of = [&used](std::uint32_t layer)
        {
            return static_cast<std::uint32_t>(std::distance(used.begin(), used.find(layer)));
        };
        std::vector<HeardStretch> kept;
        for (HeardStretch choice : lane.choices)
        {
            if (used.count(choice.layer) != 0)
            {
                choice.layer = row_of(choice.layer);
                kept.push_back(choice);
            }
        }
        lane.choices = std::move(kept);
        for (ClipPlacement& clip : lane.clips)
        {
            clip.layer = row_of(clip.layer);
        }
    }

    /// @brief Puts a clip on a lane on the topmost row it touches.
    void settle(LaneState& lane, ClipPlacement clip)
    {
        clip.layer = top_row_under(lane, clip).value_or(0);
        lane.clips.push_back(std::move(clip));
    }

    /// @brief Takes the selected clips off every lane.
    /// @return The clips with the lane each lay on, from the top lane down.
    std::vector<std::pair<std::size_t, ClipPlacement>> lift(Arrangement& arrangement,
                                                            const ClipSelection& selection)
    {
        std::vector<std::pair<std::size_t, ClipPlacement>> lifted;
        for (std::size_t lane = 0; lane < arrangement.lanes.size(); ++lane)
        {
            std::vector<ClipPlacement> kept;
            for (ClipPlacement& clip : arrangement.lanes[lane].clips)
            {
                if (selection.count(clip.id) != 0)
                {
                    lifted.emplace_back(lane, std::move(clip));
                }
                else
                {
                    kept.push_back(std::move(clip));
                }
            }
            arrangement.lanes[lane].clips = std::move(kept);
        }
        return lifted;
    }

    /// @brief Tidies every lane.
    Arrangement tidied(Arrangement arrangement)
    {
        for (LaneState& lane : arrangement.lanes)
        {
            tidy(lane);
        }
        return arrangement;
    }

    /// @brief Changes one clip and tidies its lane; an id that names none changes nothing.
    template <typename Change>
    Arrangement with_clip_changed(const Arrangement& arrangement, std::uint64_t id, Change change)
    {
        Arrangement next = arrangement;
        const std::optional<ClipAddress> address = address_of(next, id);
        if (address.has_value())
        {
            LaneState& lane = next.lanes[address->lane];
            ClipPlacement& clip = lane.clips[address->index];
            change(clip);
            clip.fade_in_frames = std::min(clip.fade_in_frames, clip.length_frames);
            clip.fade_out_frames = std::min(clip.fade_out_frames, clip.length_frames);
            tidy(lane);
        }
        return next;
    }
} // namespace

Arrangement in_order(Arrangement arrangement)
{
    for (LaneState& lane : arrangement.lanes)
    {
        for (ClipPlacement& clip : lane.clips)
        {
            clip.id = clip.id == 0 ? arrangement.next_clip_id++ : clip.id;
        }
    }
    return tidied(std::move(arrangement));
}

Arrangement with_clip(const Arrangement& arrangement, std::size_t lane, ClipPlacement clip)
{
    Arrangement next = arrangement;
    clip.id = next.next_clip_id++;
    settle(next.lanes[lane], std::move(clip));
    return tidied(std::move(next));
}

Arrangement with_takes(const Arrangement& arrangement, std::size_t lane,
                       const std::vector<ClipPlacement>& takes)
{
    Arrangement next = arrangement;
    LaneState& state = next.lanes[lane];
    for (ClipPlacement take : takes)
    {
        take.id = next.next_clip_id++;
        const std::optional<std::uint32_t> under = top_row_under(state, take);
        take.layer = under.has_value() ? *under + 1 : 0;
        clear_choices(state, take.start_frame, clip_end(take));
        state.clips.push_back(std::move(take));
    }
    return tidied(std::move(next));
}

Arrangement with_clips_moved(const Arrangement& arrangement, const ClipSelection& selection,
                             std::int64_t frames, std::ptrdiff_t lanes)
{
    Arrangement next = arrangement;
    std::set<std::uint64_t> stacked;
    for (const LaneState& lane : arrangement.lanes)
    {
        for (const ClipPlacement& clip : lane.clips)
        {
            if (selection.count(clip.id) != 0 && is_stacked(lane, clip))
            {
                stacked.insert(clip.id);
            }
        }
    }
    auto lifted = lift(next, selection);
    if (lifted.empty())
    {
        return next;
    }
    const auto first = static_cast<std::ptrdiff_t>(lifted.front().first);
    const auto last = static_cast<std::ptrdiff_t>(lifted.back().first);
    lanes = std::clamp(lanes, -first, static_cast<std::ptrdiff_t>(next.lanes.size()) - 1 - last);
    for (const auto& [lane, clip] : lifted)
    {
        frames = std::max(frames, -static_cast<std::int64_t>(clip.start_frame));
    }
    for (auto& [lane, clip] : lifted)
    {
        LaneState& target =
            next.lanes[static_cast<std::size_t>(static_cast<std::ptrdiff_t>(lane) + lanes)];
        clip.start_frame =
            static_cast<std::uint64_t>(static_cast<std::int64_t>(clip.start_frame) + frames);
        const bool keeps_row =
            lanes == 0 && stacked.count(clip.id) != 0 && top_row_under(target, clip).has_value();
        if (keeps_row)
        {
            target.clips.push_back(std::move(clip));
        }
        else
        {
            settle(target, std::move(clip));
        }
    }
    return tidied(std::move(next));
}

Arrangement with_edge_at(const Arrangement& arrangement, std::uint64_t id, ClipEdge edge,
                         std::uint64_t frame, std::uint64_t take_frames)
{
    return with_clip_changed(
        arrangement, id,
        [edge, frame, take_frames](ClipPlacement& clip)
        {
            const std::uint64_t shortest = std::min(K_SHORTEST_CLIP_FRAMES, clip.length_frames);
            if (edge == ClipEdge::Begin)
            {
                const std::uint64_t earliest =
                    clip.start_frame - std::min(clip.take_offset, clip.start_frame);
                const std::uint64_t start =
                    std::clamp(frame, earliest, clip_end(clip) - shortest);
                clip.take_offset = clip.take_offset + start - clip.start_frame;
                clip.length_frames = clip.length_frames + clip.start_frame - start;
                clip.start_frame = start;
                return;
            }
            const std::uint64_t longest = take_frames > clip.take_offset
                                              ? take_frames - clip.take_offset
                                              : clip.length_frames;
            const std::uint64_t wanted = frame > clip.start_frame ? frame - clip.start_frame : 0;
            clip.length_frames = std::clamp(wanted, std::min(shortest, longest), longest);
        });
}

Arrangement with_fade(const Arrangement& arrangement, std::uint64_t id, ClipEdge edge,
                      std::uint64_t frames)
{
    return with_clip_changed(arrangement, id,
                             [edge, frames](ClipPlacement& clip)
                             {
                                 (edge == ClipEdge::Begin ? clip.fade_in_frames
                                                          : clip.fade_out_frames) = frames;
                             });
}

Arrangement with_level(const Arrangement& arrangement, const ClipSelection& selection,
                       float level_db)
{
    Arrangement next = arrangement;
    for (LaneState& lane : next.lanes)
    {
        for (ClipPlacement& clip : lane.clips)
        {
            clip.level_db = selection.count(clip.id) != 0 ? level_db : clip.level_db;
        }
    }
    return next;
}

Arrangement with_split(const Arrangement& arrangement, const ClipSelection& selection,
                       std::uint64_t frame)
{
    Arrangement next = arrangement;
    for (LaneState& lane : next.lanes)
    {
        std::vector<ClipPlacement> halves;
        for (ClipPlacement& clip : lane.clips)
        {
            if (selection.count(clip.id) == 0 || frame <= clip.start_frame ||
                frame >= clip_end(clip))
            {
                continue;
            }
            ClipPlacement second = clip;
            const std::uint64_t cut = frame - clip.start_frame;
            second.id = next.next_clip_id++;
            second.start_frame = frame;
            second.take_offset = clip.take_offset + cut;
            second.length_frames = clip.length_frames - cut;
            second.fade_in_frames = 0;
            second.fade_out_frames = std::min(clip.fade_out_frames, second.length_frames);
            clip.length_frames = cut;
            clip.fade_in_frames = std::min(clip.fade_in_frames, cut);
            clip.fade_out_frames = 0;
            halves.push_back(std::move(second));
        }
        lane.clips.insert(lane.clips.end(), halves.begin(), halves.end());
    }
    return tidied(std::move(next));
}

Arrangement without_clips(const Arrangement& arrangement, const ClipSelection& selection)
{
    Arrangement next = arrangement;
    lift(next, selection);
    return tidied(std::move(next));
}

ClipBoard copied_clips(const Arrangement& arrangement, const ClipSelection& selection)
{
    Arrangement source = arrangement;
    ClipBoard board;
    std::uint64_t first_frame = std::numeric_limits<std::uint64_t>::max();
    for (auto& [lane, clip] : lift(source, selection))
    {
        first_frame = std::min(first_frame, clip.start_frame);
        board.entries.push_back({lane, std::move(clip)});
    }
    // The clips were lifted from the top lane down.
    const std::size_t top = board.entries.empty() ? 0 : board.entries.front().lane;
    for (ClipBoard::Entry& entry : board.entries)
    {
        entry.clip.start_frame -= first_frame;
        entry.lane -= top;
    }
    return board;
}

Arrangement with_pasted(const Arrangement& arrangement, const ClipBoard& board, std::size_t lane,
                        std::uint64_t frame)
{
    Arrangement next = arrangement;
    for (const ClipBoard::Entry& entry : board.entries)
    {
        if (lane + entry.lane >= next.lanes.size())
        {
            continue;
        }
        ClipPlacement clip = entry.clip;
        clip.id = next.next_clip_id++;
        clip.start_frame += frame;
        settle(next.lanes[lane + entry.lane], std::move(clip));
    }
    return tidied(std::move(next));
}

Arrangement with_duplicates(const Arrangement& arrangement, const ClipSelection& selection)
{
    std::uint64_t end = 0;
    std::size_t top = arrangement.lanes.size();
    for (std::size_t lane = 0; lane < arrangement.lanes.size(); ++lane)
    {
        for (const ClipPlacement& clip : arrangement.lanes[lane].clips)
        {
            if (selection.count(clip.id) != 0)
            {
                end = std::max(end, clip_end(clip));
                top = std::min(top, lane);
            }
        }
    }
    return with_pasted(arrangement, copied_clips(arrangement, selection), top, end);
}

Arrangement with_choice(const Arrangement& arrangement, std::size_t lane, HeardStretch choice)
{
    Arrangement next = arrangement;
    LaneState& state = next.lanes[lane];
    if (choice.begin_frame >= choice.end_frame)
    {
        return next;
    }
    clear_choices(state, choice.begin_frame, choice.end_frame);
    state.choices.push_back(choice);
    std::sort(state.choices.begin(), state.choices.end(),
              [](const HeardStretch& left, const HeardStretch& right)
              {
                  return left.begin_frame < right.begin_frame;
              });
    std::vector<HeardStretch> joined;
    for (const HeardStretch& stretch : state.choices)
    {
        const bool goes_on = !joined.empty() && joined.back().layer == stretch.layer &&
                             joined.back().end_frame == stretch.begin_frame;
        if (goes_on)
        {
            joined.back().end_frame = stretch.end_frame;
        }
        else
        {
            joined.push_back(stretch);
        }
    }
    state.choices = std::move(joined);
    return next;
}

ClipSelection clips_added(const Arrangement& before, const Arrangement& after)
{
    ClipSelection added;
    for (const LaneState& lane : after.lanes)
    {
        for (const ClipPlacement& clip : lane.clips)
        {
            if (clip.id >= before.next_clip_id)
            {
                added.insert(clip.id);
            }
        }
    }
    return added;
}

ClipSelection clips_at(const Arrangement& arrangement, std::uint64_t frame)
{
    ClipSelection crossed;
    for (const LaneState& lane : arrangement.lanes)
    {
        for (const ClipPlacement& clip : lane.clips)
        {
            if (clip.start_frame < frame && frame < clip_end(clip))
            {
                crossed.insert(clip.id);
            }
        }
    }
    return crossed;
}
