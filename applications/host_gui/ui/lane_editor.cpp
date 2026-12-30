/**************************************************************************/
/* lane_editor.cpp                                                        */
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
 * @file lane_editor.cpp
 * @brief Implements the selection of clips and the edits that work on it.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/lane_editor.hpp"

#include <algorithm>
#include <iterator>
#include <utility>

namespace ui
{
    const ClipSelection& LaneEditor::selection() const noexcept
    {
        return selection_;
    }

    void LaneEditor::select(ClipSelection selection)
    {
        selection_ = std::move(selection);
    }

    void LaneEditor::select_all(const Arrangement& arrangement)
    {
        selection_.clear();
        for (const LaneState& lane : arrangement.lanes)
        {
            for (const ClipPlacement& clip : lane.clips)
            {
                selection_.insert(clip.id);
            }
        }
    }

    void LaneEditor::toggle(std::uint64_t clip)
    {
        if (selection_.erase(clip) == 0)
        {
            selection_.insert(clip);
        }
    }

    void LaneEditor::follow(const Arrangement& arrangement)
    {
        for (auto clip = selection_.begin(); clip != selection_.end();)
        {
            clip = address_of(arrangement, *clip).has_value() ? std::next(clip)
                                                              : selection_.erase(clip);
        }
    }

    std::optional<HeardStretch> LaneEditor::extent(const Arrangement& arrangement) const
    {
        std::optional<HeardStretch> extent;
        for (const std::uint64_t id : selection_)
        {
            const std::optional<ClipAddress> address = address_of(arrangement, id);
            if (!address.has_value())
            {
                continue;
            }
            const ClipPlacement& clip = arrangement.lanes[address->lane].clips[address->index];
            if (!extent.has_value())
            {
                extent = HeardStretch{clip.start_frame, clip_end(clip), clip.layer};
            }
            extent->begin_frame = std::min(extent->begin_frame, clip.start_frame);
            extent->end_frame = std::max(extent->end_frame, clip_end(clip));
        }
        return extent;
    }

    void LaneEditor::commit_and_select(ArrangementDesk& desk, Arrangement next)
    {
        ClipSelection added = clips_added(desk.arrangement(), next);
        if (added.empty())
        {
            return;
        }
        desk.commit(std::move(next));
        selection_ = std::move(added);
    }

    void LaneEditor::split(ArrangementDesk& desk, std::uint64_t frame)
    {
        const Arrangement& now = desk.arrangement();
        commit_and_select(desk,
                          with_split(now, selection_.empty() ? clips_at(now, frame) : selection_,
                                     frame));
    }

    void LaneEditor::duplicate(ArrangementDesk& desk)
    {
        commit_and_select(desk, with_duplicates(desk.arrangement(), selection_));
    }

    void LaneEditor::copy(const ArrangementDesk& desk)
    {
        if (!selection_.empty())
        {
            board_ = copied_clips(desk.arrangement(), selection_);
        }
    }

    bool LaneEditor::has_copies() const noexcept
    {
        return !board_.entries.empty();
    }

    void LaneEditor::paste(ArrangementDesk& desk, std::size_t lane, std::uint64_t frame)
    {
        commit_and_select(desk, with_pasted(desk.arrangement(), board_, lane, frame));
    }

    void LaneEditor::remove(ArrangementDesk& desk)
    {
        if (selection_.empty())
        {
            return;
        }
        desk.commit(without_clips(desk.arrangement(), selection_));
        selection_.clear();
    }
} // namespace ui
