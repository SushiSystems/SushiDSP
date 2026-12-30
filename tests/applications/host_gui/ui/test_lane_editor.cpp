/**************************************************************************/
/* test_lane_editor.cpp                                                   */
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
 * @file test_lane_editor.cpp
 * @brief Tests the selection of the lanes and the edits made on it.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/lane_states.hpp"
#include "applications/host_gui/ui/held_arrangement.hpp"
#include "ui/lane_editor.hpp"

namespace
{
    using TestSupport::arrangement_of;
    using TestSupport::clip_of;
    using TestSupport::selection_of;

    /// @brief Holds two clips on the first lane and one on the second.
    class Small_LaneEditor : public ::testing::Test
    {
        protected:
            Small_LaneEditor()
            {
                desk_.lanes = arrangement_of(
                    {{clip_of("a", 0, 1000), clip_of("b", 5000, 1000)}, {clip_of("c", 200, 1000)}});
            }

            TestSupport::HeldArrangement desk_;
            ui::LaneEditor editor_;
    };
} // namespace

TEST_F(Small_LaneEditor, ToggleTakesAClipInAndOut)
{
    editor_.select({1});

    editor_.toggle(2);
    EXPECT_EQ(editor_.selection(), (ClipSelection{1, 2}));
    editor_.toggle(1);

    EXPECT_EQ(editor_.selection(), ClipSelection{2});
}

TEST_F(Small_LaneEditor, SelectAllTakesTheClipsOfEveryLane)
{
    editor_.select_all(desk_.lanes);

    EXPECT_EQ(editor_.selection(), selection_of(desk_.lanes, {"a", "b", "c"}));
}

TEST_F(Small_LaneEditor, ThereAreCopiesOnlyAfterACopy)
{
    const bool had_copies = editor_.has_copies();
    editor_.select(selection_of(desk_.lanes, {"a"}));

    editor_.copy(desk_);

    EXPECT_FALSE(had_copies);
    EXPECT_TRUE(editor_.has_copies());
}

TEST_F(Small_LaneEditor, AClipThatIsGoneLeavesTheSelection)
{
    const ClipSelection kept = selection_of(desk_.lanes, {"a"});
    editor_.select(selection_of(desk_.lanes, {"a", "b"}));

    editor_.follow(without_clips(desk_.lanes, selection_of(desk_.lanes, {"b"})));

    EXPECT_EQ(editor_.selection(), kept);
}

TEST_F(Small_LaneEditor, TheExtentRunsFromTheFirstClipToTheLast)
{
    editor_.select(selection_of(desk_.lanes, {"b", "c"}));

    const std::optional<HeardStretch> extent = editor_.extent(desk_.lanes);

    ASSERT_TRUE(extent.has_value());
    EXPECT_EQ(extent->begin_frame, 200u);
    EXPECT_EQ(extent->end_frame, 6000u);
}

TEST_F(Small_LaneEditor, WithNothingSelectedThereIsNoExtent)
{
    EXPECT_FALSE(editor_.extent(desk_.lanes).has_value());
}

TEST_F(Small_LaneEditor, ASplitCutsTheSelectedClipsAlone)
{
    editor_.select(selection_of(desk_.lanes, {"a"}));

    editor_.split(desk_, 500);

    EXPECT_EQ(desk_.lanes.lanes[0].clips.size(), 3u);
    EXPECT_EQ(desk_.lanes.lanes[1].clips.size(), 1u);
}

TEST_F(Small_LaneEditor, ASplitWithNothingSelectedCutsEveryClipThere)
{
    editor_.split(desk_, 500);

    EXPECT_EQ(desk_.lanes.lanes[0].clips.size(), 3u);
    EXPECT_EQ(desk_.lanes.lanes[1].clips.size(), 2u);
}

TEST_F(Small_LaneEditor, ASplitWhereNoClipIsLeavesNoStepToUndo)
{
    editor_.split(desk_, 3000);

    EXPECT_EQ(desk_.commits, 0);
}

TEST_F(Small_LaneEditor, DuplicatingSelectsTheNewClips)
{
    editor_.select(selection_of(desk_.lanes, {"c"}));

    editor_.duplicate(desk_);

    ASSERT_EQ(desk_.lanes.lanes[1].clips.size(), 2u);
    EXPECT_EQ(editor_.selection(), ClipSelection{desk_.lanes.lanes[1].clips[1].id});
}

TEST_F(Small_LaneEditor, CopiedClipsArePastedOnAnotherLane)
{
    editor_.select(selection_of(desk_.lanes, {"a"}));
    editor_.copy(desk_);

    editor_.paste(desk_, 1, 9000);

    ASSERT_EQ(desk_.lanes.lanes[1].clips.size(), 2u);
    EXPECT_EQ(desk_.lanes.lanes[1].clips[1].path, "a");
    EXPECT_EQ(desk_.lanes.lanes[1].clips[1].start_frame, 9000u);
}

TEST_F(Small_LaneEditor, RemovingWithNothingSelectedLeavesNoStepToUndo)
{
    editor_.remove(desk_);

    EXPECT_EQ(desk_.commits, 0);
}

TEST_F(Small_LaneEditor, RemovedClipsAreNoLongerSelected)
{
    editor_.select(selection_of(desk_.lanes, {"a", "c"}));

    editor_.remove(desk_);

    EXPECT_EQ(desk_.lanes.lanes[0].clips.size(), 1u);
    EXPECT_TRUE(desk_.lanes.lanes[1].clips.empty());
    EXPECT_TRUE(editor_.selection().empty());
}
