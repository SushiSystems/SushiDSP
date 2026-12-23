/**************************************************************************/
/* test_arrangement_edits.cpp                                             */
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
 * @file test_arrangement_edits.cpp
 * @brief Tests what each edit makes of an arrangement.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/lane_states.hpp"
#include "arrangement_edits.hpp"

using TestSupport::arrangement_of;
using TestSupport::clip_named;
using TestSupport::clip_of;
using TestSupport::selection_of;

namespace
{
    /// @brief Names the takes of a lane's clips, in the order they start.
    std::vector<std::string> takes_on(const Arrangement& arrangement, std::size_t lane)
    {
        std::vector<std::string> names;
        for (const ClipPlacement& clip : arrangement.lanes.at(lane).clips)
        {
            names.push_back(clip.path);
        }
        return names;
    }

    /// @brief Names where an edge is dragged and the clip that comes of it. The clip plays frames
    /// 1000 to 6000 of its take from timeline frame 5000 on, and the take holds 10000.
    struct EdgeRow
    {
            const char* name;
            ClipEdge edge;
            std::uint64_t frame;
            std::uint64_t start;
            std::uint64_t offset;
            std::uint64_t length;
    };

    class Small_ArrangementEdge : public ::testing::TestWithParam<EdgeRow>
    {
    };
} // namespace

TEST(Small_ArrangementEdits, AClipPutOnAnotherLiesOnItsRow)
{
    const Arrangement before = arrangement_of({{clip_of("a", 0, 1000)}});

    const Arrangement after = with_clip(before, 0, clip_of("b", 500, 1000));

    EXPECT_EQ(takes_on(after, 0), (std::vector<std::string>{"a", "b"}));
    EXPECT_EQ(clip_named(after, "b").layer, clip_named(after, "a").layer);
}

TEST(Small_ArrangementEdits, ATakeRecordedOverAClipLiesOnARowAboveIt)
{
    const Arrangement before = arrangement_of({{clip_of("a", 0, 1000)}});

    const Arrangement after = with_takes(before, 0, {clip_of("b", 500, 1000)});

    EXPECT_EQ(takes_on(after, 0), (std::vector<std::string>{"a", "b"}));
    EXPECT_EQ(clip_named(after, "a").layer, 0u);
    EXPECT_EQ(clip_named(after, "b").layer, 1u);
}

TEST(Small_ArrangementEdits, EachPassOfALoopLiesOnARowOfItsOwn)
{
    const Arrangement before = arrangement_of({{}});

    const Arrangement after = with_takes(
        before, 0, {clip_of("one", 0, 1000), clip_of("two", 0, 1000), clip_of("three", 0, 1000)});

    EXPECT_EQ(clip_named(after, "one").layer, 0u);
    EXPECT_EQ(clip_named(after, "two").layer, 1u);
    EXPECT_EQ(clip_named(after, "three").layer, 2u);
}

TEST(Small_ArrangementEdits, ATakeRecordedOverAChosenStretchIsHeardThere)
{
    const Arrangement chosen = with_choice(
        arrangement_of({{clip_of("a", 0, 1000), clip_of("b", 0, 1000, 1)}}), 0, {0, 1000, 0});

    const Arrangement after = with_takes(chosen, 0, {clip_of("c", 200, 300)});

    const std::vector<HeardStretch>& choices = after.lanes[0].choices;
    ASSERT_EQ(choices.size(), 2u);
    EXPECT_EQ(choices[0].end_frame, 200u);
    EXPECT_EQ(choices[1].begin_frame, 500u);
}

TEST(Small_ArrangementEdits, ClipsMoveAsOneGroupAcrossTheLanes)
{
    const Arrangement before =
        arrangement_of({{clip_of("a", 1000, 100)}, {clip_of("b", 1500, 100)}, {}});

    const Arrangement after = with_clips_moved(before, selection_of(before, {"a", "b"}), 500, 1);

    EXPECT_TRUE(after.lanes[0].clips.empty());
    EXPECT_EQ(takes_on(after, 1), std::vector<std::string>{"a"});
    EXPECT_EQ(takes_on(after, 2), std::vector<std::string>{"b"});
    EXPECT_EQ(clip_named(after, "a").start_frame, 1500u);
    EXPECT_EQ(clip_named(after, "b").start_frame, 2000u);
}

TEST(Small_ArrangementEdits, AMovedGroupStopsAtTheBeginningAndAtTheLastLaneWithItsShapeKept)
{
    const Arrangement before =
        arrangement_of({{clip_of("a", 1000, 100)}, {clip_of("b", 1500, 100)}});

    const Arrangement after = with_clips_moved(before, selection_of(before, {"a", "b"}), -5000, 7);

    EXPECT_EQ(takes_on(after, 0), std::vector<std::string>{"a"});
    EXPECT_EQ(takes_on(after, 1), std::vector<std::string>{"b"});
    EXPECT_EQ(clip_named(after, "a").start_frame, 0u);
    EXPECT_EQ(clip_named(after, "b").start_frame, 500u);
}

TEST(Small_ArrangementEdits, ATakeMovedOverTheOnesUnderItKeepsItsRow)
{
    const Arrangement before = arrangement_of({{clip_of("a", 0, 1000), clip_of("b", 0, 1000, 1)}});

    const Arrangement after = with_clips_moved(before, selection_of(before, {"b"}), 200, 0);

    EXPECT_EQ(clip_named(after, "b").layer, 1u);
}

TEST(Small_ArrangementEdits, ATakeMovedToAFreePlaceLeavesNoEmptyRow)
{
    const Arrangement before = arrangement_of({{clip_of("a", 0, 1000), clip_of("b", 0, 1000, 1)}});

    const Arrangement after = with_clips_moved(before, selection_of(before, {"b"}), 5000, 0);

    EXPECT_EQ(clip_named(after, "b").layer, 0u);
}

TEST_P(Small_ArrangementEdge, AnEdgeGoesWhereItIsDraggedButNoFurtherThanTheTake)
{
    ClipPlacement clip = clip_of("a", 5000, 5000);
    clip.take_offset = 1000;
    const Arrangement before = arrangement_of({{clip}});

    const Arrangement after = with_edge_at(before, clip_named(before, "a").id, GetParam().edge,
                                           GetParam().frame, 10000);

    const ClipPlacement dragged = clip_named(after, "a");
    EXPECT_EQ(dragged.start_frame, GetParam().start);
    EXPECT_EQ(dragged.take_offset, GetParam().offset);
    EXPECT_EQ(dragged.length_frames, GetParam().length);
}

INSTANTIATE_TEST_SUITE_P(
    Rows, Small_ArrangementEdge,
    ::testing::Values(EdgeRow{"BeginLater", ClipEdge::Begin, 6000, 6000, 2000, 4000},
                      EdgeRow{"BeginBeforeTheTake", ClipEdge::Begin, 0, 4000, 0, 6000},
                      EdgeRow{"BeginPastTheEnd", ClipEdge::Begin, 20000, 9760, 5760,
                              K_SHORTEST_CLIP_FRAMES},
                      EdgeRow{"EndEarlier", ClipEdge::End, 8000, 5000, 1000, 3000},
                      EdgeRow{"EndPastTheTake", ClipEdge::End, 90000, 5000, 1000, 9000},
                      EdgeRow{"EndBeforeTheBeginning", ClipEdge::End, 100, 5000, 1000,
                              K_SHORTEST_CLIP_FRAMES}),
    [](const ::testing::TestParamInfo<EdgeRow>& info)
    {
        return std::string(info.param.name);
    });

TEST(Small_ArrangementEdits, AFadeIsNoLongerThanItsClip)
{
    const Arrangement before = arrangement_of({{clip_of("a", 0, 1000)}});

    const Arrangement after =
        with_fade(before, clip_named(before, "a").id, ClipEdge::End, 1000000);

    EXPECT_EQ(clip_named(after, "a").fade_out_frames, 1000u);
    EXPECT_EQ(clip_named(after, "a").fade_in_frames, 0u);
}

TEST(Small_ArrangementEdits, ALevelIsGivenToTheSelectedClipsAlone)
{
    const Arrangement before = arrangement_of({{clip_of("a", 0, 100)}, {clip_of("b", 0, 100)}});

    const Arrangement after = with_level(before, selection_of(before, {"b"}), -6.0f);

    EXPECT_EQ(clip_named(after, "a").level_db, 0.0f);
    EXPECT_EQ(clip_named(after, "b").level_db, -6.0f);
}

TEST(Small_ArrangementEdits, ASplitClipPlaysTheSameAcrossTheCut)
{
    ClipPlacement clip = clip_of("a", 1000, 5000);
    clip.take_offset = 300;
    clip.fade_in_frames = 200;
    clip.fade_out_frames = 400;
    const Arrangement before = arrangement_of({{clip}});

    const Arrangement after = with_split(before, selection_of(before, {"a"}), 2500);

    ASSERT_EQ(after.lanes[0].clips.size(), 2u);
    const ClipPlacement& first = after.lanes[0].clips[0];
    const ClipPlacement& second = after.lanes[0].clips[1];
    EXPECT_EQ(clip_end(first), second.start_frame);
    EXPECT_EQ(first.take_offset + first.length_frames, second.take_offset);
    EXPECT_EQ(clip_end(second), 6000u);
    EXPECT_EQ(first.fade_out_frames + second.fade_in_frames, 0u);
    EXPECT_EQ(second.fade_out_frames, 400u);
}

TEST(Small_ArrangementEdits, ASplitOutsideAClipLeavesItWhole)
{
    const Arrangement before = arrangement_of({{clip_of("a", 1000, 5000)}});

    EXPECT_EQ(with_split(before, selection_of(before, {"a"}), 1000).lanes[0].clips.size(), 1u);
}

TEST(Small_ArrangementEdits, TheClipsTakenOffLeaveTheOthersWhereTheyWere)
{
    const Arrangement before = arrangement_of({{clip_of("a", 0, 100), clip_of("b", 500, 100)}});

    const Arrangement after = without_clips(before, selection_of(before, {"a"}));

    EXPECT_EQ(takes_on(after, 0), std::vector<std::string>{"b"});
    EXPECT_EQ(clip_named(after, "b").start_frame, 500u);
}

TEST(Small_ArrangementEdits, PastedClipsKeepTheirPlacesToOneAnother)
{
    const Arrangement before =
        arrangement_of({{clip_of("a", 1000, 100)}, {clip_of("b", 1300, 100)}, {}});
    const ClipBoard board = copied_clips(before, selection_of(before, {"a", "b"}));

    const Arrangement after = with_pasted(before, board, 1, 8000);

    EXPECT_EQ(after.lanes[1].clips.back().path, "a");
    EXPECT_EQ(after.lanes[1].clips.back().start_frame, 8000u);
    EXPECT_EQ(after.lanes[2].clips.back().start_frame, 8300u);
}

TEST(Small_ArrangementEdits, AClipPastedUnderTheLastLaneIsLeftOut)
{
    const Arrangement before = arrangement_of({{clip_of("a", 0, 100)}, {clip_of("b", 0, 100)}});
    const ClipBoard board = copied_clips(before, selection_of(before, {"a", "b"}));

    const Arrangement after = with_pasted(before, board, 1, 8000);

    EXPECT_EQ(takes_on(after, 1), (std::vector<std::string>{"b", "a"}));
}

TEST(Small_ArrangementEdits, DuplicatesFollowWhereTheLastOfTheClipsEnds)
{
    const Arrangement before = arrangement_of({{clip_of("a", 1000, 100), clip_of("b", 1300, 200)}});

    const Arrangement after = with_duplicates(before, selection_of(before, {"a", "b"}));

    ASSERT_EQ(after.lanes[0].clips.size(), 4u);
    EXPECT_EQ(after.lanes[0].clips[2].start_frame, 1500u);
    EXPECT_EQ(after.lanes[0].clips[3].start_frame, 1800u);
}

TEST(Small_ArrangementEdits, AChoiceReplacesTheOnesItCovers)
{
    const Arrangement lane = arrangement_of(
        {{clip_of("a", 0, 900), clip_of("b", 0, 900, 1), clip_of("c", 0, 900, 2)}});

    const Arrangement after = with_choice(with_choice(lane, 0, {0, 900, 0}), 0, {300, 600, 1});

    const std::vector<HeardStretch>& choices = after.lanes[0].choices;
    ASSERT_EQ(choices.size(), 3u);
    EXPECT_EQ(choices[1].begin_frame, 300u);
    EXPECT_EQ(choices[1].end_frame, 600u);
    EXPECT_EQ(choices[1].layer, 1u);
}

TEST(Small_ArrangementEdits, TwoChoicesOfOneRowThatMeetBecomeOne)
{
    const Arrangement lane = arrangement_of({{clip_of("a", 0, 900), clip_of("b", 0, 900, 1)}});

    const Arrangement after = with_choice(with_choice(lane, 0, {0, 300, 0}), 0, {300, 600, 0});

    ASSERT_EQ(after.lanes[0].choices.size(), 1u);
    EXPECT_EQ(after.lanes[0].choices[0].end_frame, 600u);
}

TEST(Small_ArrangementEdits, AChoiceOfARowThatLostItsClipsIsDropped)
{
    const Arrangement chosen = with_choice(
        arrangement_of({{clip_of("a", 0, 900), clip_of("b", 0, 900, 1)}}), 0, {0, 900, 0});

    const Arrangement after = without_clips(chosen, selection_of(chosen, {"a"}));

    EXPECT_TRUE(after.lanes[0].choices.empty());
}

TEST(Small_ArrangementEdits, TheClipsAnEditAddedAreNamed)
{
    const Arrangement before = arrangement_of({{clip_of("a", 0, 100)}});

    const Arrangement after = with_clip(before, 0, clip_of("b", 500, 100));

    EXPECT_EQ(clips_added(before, after), selection_of(after, {"b"}));
}

TEST(Small_ArrangementEdits, AFrameNamesTheClipsItCrossesAndNoneItOnlyTouches)
{
    const Arrangement lanes = arrangement_of(
        {{clip_of("a", 0, 1000)}, {clip_of("b", 500, 1000)}, {clip_of("c", 200, 1000)}});

    EXPECT_EQ(clips_at(lanes, 500), selection_of(lanes, {"a", "c"}));
}
