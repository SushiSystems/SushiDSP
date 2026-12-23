/**************************************************************************/
/* arrangement_history.cpp                                                */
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
 * @file arrangement_history.cpp
 * @brief Implements the steps an arrangement can go back and forth.
 * @author Mustafa Garip & Sushi Systems
 */

#include "arrangement_history.hpp"

#include <algorithm>
#include <utility>

namespace
{
    /// @brief Moves a state from one pile to the other, which takes the one on show.
    Arrangement step(std::vector<Arrangement>& from, std::vector<Arrangement>& to,
                     Arrangement present)
    {
        Arrangement state = std::move(from.back());
        from.pop_back();
        // An id is given once, so a clip made after the step never takes another's name.
        state.next_clip_id = std::max(state.next_clip_id, present.next_clip_id);
        to.push_back(std::move(present));
        return state;
    }
} // namespace

void ArrangementHistory::note(Arrangement before)
{
    forth_.clear();
    if (back_.size() == K_STEPS)
    {
        back_.erase(back_.begin());
    }
    back_.push_back(std::move(before));
}

bool ArrangementHistory::can_undo() const noexcept
{
    return !back_.empty();
}

bool ArrangementHistory::can_redo() const noexcept
{
    return !forth_.empty();
}

Arrangement ArrangementHistory::undo(Arrangement present)
{
    return step(back_, forth_, std::move(present));
}

Arrangement ArrangementHistory::redo(Arrangement present)
{
    return step(forth_, back_, std::move(present));
}

std::vector<const Arrangement*> ArrangementHistory::neighbours() const
{
    std::vector<const Arrangement*> states;
    for (const std::vector<Arrangement>* pile : {&back_, &forth_})
    {
        if (!pile->empty())
        {
            states.push_back(&pile->back());
        }
    }
    return states;
}

void ArrangementHistory::add_lane()
{
    for (std::vector<Arrangement>* pile : {&back_, &forth_})
    {
        for (Arrangement& state : *pile)
        {
            state.lanes.emplace_back();
        }
    }
}

void ArrangementHistory::remove_lane(std::size_t lane)
{
    for (std::vector<Arrangement>* pile : {&back_, &forth_})
    {
        for (Arrangement& state : *pile)
        {
            state.lanes.erase(state.lanes.begin() + static_cast<std::ptrdiff_t>(lane));
        }
    }
}

void ArrangementHistory::clear() noexcept
{
    back_.clear();
    forth_.clear();
}
