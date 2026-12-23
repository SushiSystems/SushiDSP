/**************************************************************************/
/* test_clip_gesture.cpp                                                  */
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
 * @file test_clip_gesture.cpp
 * @brief Tests what the pointer holds of a clip and what a drag makes of it.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/lane_states.hpp"
#include "ui/clip_gesture.hpp"

namespace
{
    using TestSupport::arrangement_of;
    using TestSupport::clip_named;
    using TestSupport::clip_of;
    using ui::ClipGesture;
    using ui::ClipGrip;

    /// @brief Holds a clip drawn 200 units wide and 60 high.
    constexpr ui::Rect K_CLIP{100.0f, 50.0f, 200.0f, 60.0f};

    /// @brief Rounds a frame down to a thousand.
    std::uint64_t to_thousands(std::uint64_t frame)
    {
        return frame / 1000u * 1000u;
    }

    /// @brief Holds a point on the clip, whose fades are 40 and 30 units long, and what it holds.
    struct GripRow
    {
            const char* name;
            ui::Vec2 point;
            ClipGrip grip;
    };

    class Small_ClipGrip : public ::testing::TestWithParam<GripRow>
    {
    };

    /// @brief Holds an arrangement of two clips and drags the first by its grip.
    class Small_ClipGesture : public ::testing::Test
    {
        protected:
            /// @brief Drags clip a from frame 5500 to another and to a lane.
            ClipPlacement dragged(ClipGrip grip, std::uint64_t to, std::size_t lane = 0) const
            {
                const std::uint64_t id = clip_named(lanes_, "a").id;
                return clip_named(ClipGesture(id, grip, {5500, 0})
                                      .applied(lanes_, {id}, {to, lane}, to_thousands, 100000),
                                  "a");
            }

            Arrangement lanes_ = arrangement_of({{clip_of("a", 5000, 4000)}, {}});
    };
} // namespace

TEST_P(Small_ClipGrip, APointHoldsWhatItIsNearestTo)
{
    EXPECT_EQ(ui::grip_at(K_CLIP, 40.0f, 30.0f, GetParam().point), GetParam().grip);
}

INSTANTIATE_TEST_SUITE_P(
    Rows, Small_ClipGrip,
    ::testing::Values(GripRow{"LeftSide", {102.0f, 90.0f}, ClipGrip::Begin},
                      GripRow{"RightSide", {298.0f, 90.0f}, ClipGrip::End},
                      GripRow{"Middle", {200.0f, 90.0f}, ClipGrip::Body},
                      GripRow{"EndOfTheFadeIn", {141.0f, 55.0f}, ClipGrip::FadeIn},
                      GripRow{"BeginOfTheFadeOut", {269.0f, 55.0f}, ClipGrip::FadeOut},
                      GripRow{"UnderTheEndOfTheFadeIn", {141.0f, 90.0f}, ClipGrip::Body}),
    [](const ::testing::TestParamInfo<GripRow>& info)
    {
        return std::string(info.param.name);
    });

TEST(Small_ClipGripOfAShortClip, AShortClipCanStillBeHeldByItsBody)
{
    EXPECT_EQ(ui::grip_at({100.0f, 50.0f, 20.0f, 60.0f}, 0.0f, 0.0f, {110.0f, 55.0f}),
              ClipGrip::Body);
}

TEST_F(Small_ClipGesture, ABodyMovesItsClipSoThatItBeginsOnTheGrid)
{
    const ClipPlacement moved = dragged(ClipGrip::Body, 7800);

    EXPECT_EQ(moved.start_frame, 7000u);
    EXPECT_EQ(moved.length_frames, 4000u);
}

TEST_F(Small_ClipGesture, AnEdgeTrimsToTheGrid)
{
    EXPECT_EQ(dragged(ClipGrip::Begin, 6800).start_frame, 6000u);
    EXPECT_EQ(dragged(ClipGrip::End, 6800).length_frames, 5000u);
}

TEST_F(Small_ClipGesture, AFadeFollowsThePointerExactly)
{
    EXPECT_EQ(dragged(ClipGrip::FadeIn, 5737).fade_in_frames, 237u);
    EXPECT_EQ(dragged(ClipGrip::FadeOut, 5263).fade_out_frames, 237u);
}

TEST_F(Small_ClipGesture, ABodyDraggedDownChangesItsLane)
{
    const std::uint64_t id = clip_named(lanes_, "a").id;

    const Arrangement after = ClipGesture(id, ClipGrip::Body, {5500, 0})
                                  .applied(lanes_, {id}, {5500, 1}, to_thousands, 100000);

    EXPECT_TRUE(after.lanes[0].clips.empty());
    EXPECT_EQ(after.lanes[1].clips.size(), 1u);
}

TEST_F(Small_ClipGesture, AClipThatIsGoneIsNotEdited)
{
    const Arrangement empty = arrangement_of({{}, {}});

    const Arrangement after = ClipGesture(77, ClipGrip::Body, {5500, 0})
                                  .applied(empty, {77}, {9500, 1}, to_thousands, 100000);

    EXPECT_TRUE(after.lanes[1].clips.empty());
}
