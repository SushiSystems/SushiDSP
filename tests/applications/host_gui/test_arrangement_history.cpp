/**************************************************************************/
/* test_arrangement_history.cpp                                           */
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
 * @file test_arrangement_history.cpp
 * @brief Tests the steps ArrangementHistory keeps.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "applications/host_gui/lane_states.hpp"
#include "arrangement_history.hpp"

using TestSupport::arrangement_of;
using TestSupport::clip_of;

namespace
{
    /// @brief Builds an arrangement of one lane whose clip begins at a frame.
    Arrangement clip_at(std::uint64_t frame)
    {
        return arrangement_of({{clip_of("a", frame, 100)}});
    }

    /// @brief Reads where the only clip begins.
    std::uint64_t start_of(const Arrangement& arrangement)
    {
        return arrangement.lanes.at(0).clips.at(0).start_frame;
    }
} // namespace

TEST(Small_ArrangementHistory, ANewHistoryHasNoSteps)
{
    const ArrangementHistory history;

    EXPECT_FALSE(history.can_undo());
    EXPECT_FALSE(history.can_redo());
}

TEST(Small_ArrangementHistory, UndoReturnsTheStateBeforeTheLastEdit)
{
    ArrangementHistory history;
    history.note(clip_at(1));
    history.note(clip_at(2));

    EXPECT_EQ(start_of(history.undo(clip_at(3))), 2u);
    EXPECT_TRUE(history.can_undo());
}

TEST(Small_ArrangementHistory, RedoReturnsTheStateThatWasUndone)
{
    ArrangementHistory history;
    history.note(clip_at(1));
    const Arrangement undone = history.undo(clip_at(2));

    EXPECT_EQ(start_of(history.redo(undone)), 2u);
    EXPECT_FALSE(history.can_redo());
}

TEST(Small_ArrangementHistory, AnEditEndsWhatCouldBeRedone)
{
    ArrangementHistory history;
    history.note(clip_at(1));
    history.undo(clip_at(2));

    history.note(clip_at(1));

    EXPECT_FALSE(history.can_redo());
}

TEST(Small_ArrangementHistory, AnUndoneIdIsNeverGivenAgain)
{
    ArrangementHistory history;
    const Arrangement before = clip_at(1);
    const Arrangement after = with_clip(before, 0, clip_of("b", 500, 100));
    history.note(before);

    EXPECT_EQ(history.undo(after).next_clip_id, after.next_clip_id);
}

TEST(Small_ArrangementHistory, TheOldestStepGoesWhenTheHistoryIsFull)
{
    ArrangementHistory history;
    for (std::uint64_t step = 0; step <= ArrangementHistory::K_STEPS; ++step)
    {
        history.note(clip_at(step));
    }
    Arrangement present = clip_at(9999);
    while (history.can_undo())
    {
        present = history.undo(present);
    }

    EXPECT_EQ(start_of(present), 1u);
}

TEST(Small_ArrangementHistory, EveryStepFollowsALaneThatIsAddedOrRemoved)
{
    ArrangementHistory history;
    history.note(arrangement_of({{clip_of("a", 0, 100)}, {clip_of("b", 0, 100)}}));

    history.add_lane();
    history.remove_lane(0);

    const Arrangement state = history.undo(Arrangement{});
    ASSERT_EQ(state.lanes.size(), 2u);
    EXPECT_EQ(state.lanes[0].clips.at(0).path, "b");
}

TEST(Small_ArrangementHistory, TheNeighboursAreOneStepBackAndOneStepForth)
{
    ArrangementHistory history;
    history.note(clip_at(1));
    history.note(clip_at(2));
    history.undo(clip_at(3));

    const std::vector<const Arrangement*> neighbours = history.neighbours();

    ASSERT_EQ(neighbours.size(), 2u);
    EXPECT_EQ(start_of(*neighbours[0]), 1u);
    EXPECT_EQ(start_of(*neighbours[1]), 3u);
}
