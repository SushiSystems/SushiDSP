/**************************************************************************/
/* test_clip_boxes.cpp                                                    */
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
 * @file test_clip_boxes.cpp
 * @brief Tests where a lane's clips are drawn.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/lane_states.hpp"
#include "ui/clip_boxes.hpp"

namespace
{
    using TestSupport::arrangement_of;
    using TestSupport::clip_of;

    /// @brief Holds a view of a hundredth of a unit a frame.
    class Small_ClipBoxes : public ::testing::Test
    {
        protected:
            Small_ClipBoxes()
            {
                scale_.set_pixels_per_frame(0.01);
            }

            ui::TimelineScale scale_;
    };
} // namespace

TEST_F(Small_ClipBoxes, AClipIsDrawnWhereItSounds)
{
    const LaneState lane = arrangement_of({{clip_of("a", 1000, 2000)}}).lanes[0];

    const std::vector<ui::ClipBox> boxes = ui::heard_boxes(lane, {10.0f, 100.0f, 0}, scale_);

    ASSERT_EQ(boxes.size(), 1u);
    EXPECT_FLOAT_EQ(boxes[0].rect.x, 10.0f);
    EXPECT_FLOAT_EQ(boxes[0].rect.w, 20.0f);
    EXPECT_FLOAT_EQ(boxes[0].rect.y, 10.0f + ui::K_CLIP_MARGIN);
    EXPECT_FLOAT_EQ(boxes[0].rect.h, 100.0f - 2.0f * ui::K_CLIP_MARGIN);
    EXPECT_TRUE(boxes[0].has_begin && boxes[0].has_end);
}

TEST_F(Small_ClipBoxes, AClipCoveredInTheMiddleHasNoEdgesThere)
{
    const LaneState lane =
        arrangement_of({{clip_of("under", 0, 100000), clip_of("over", 40000, 20000, 1)}}).lanes[0];

    const std::vector<ui::ClipBox> boxes = ui::heard_boxes(lane, {0.0f, 100.0f, 0}, scale_);

    ASSERT_EQ(boxes.size(), 3u);
    EXPECT_TRUE(boxes[0].has_begin);
    EXPECT_FALSE(boxes[0].has_end);
    EXPECT_FALSE(boxes[2].has_begin);
    EXPECT_TRUE(boxes[2].has_end);
}

TEST_F(Small_ClipBoxes, EveryTakeIsDrawnWholeOnItsRow)
{
    const LaneState lane =
        arrangement_of({{clip_of("under", 0, 100000), clip_of("over", 40000, 20000, 1)}}).lanes[0];
    const ui::LaneRow row{0.0f, 100.0f, 2};

    const std::vector<ui::ClipBox> boxes = ui::take_boxes(lane, row, scale_);

    ASSERT_EQ(boxes.size(), 2u);
    EXPECT_FLOAT_EQ(boxes[0].rect.w, 1000.0f);
    EXPECT_FLOAT_EQ(boxes[0].rect.y, ui::take_top(row, 0) + ui::K_CLIP_MARGIN);
    EXPECT_FLOAT_EQ(boxes[1].rect.y, ui::take_top(row, 1) + ui::K_CLIP_MARGIN);
}

TEST_F(Small_ClipBoxes, APointInTwoBoxesNamesTheOneDrawnLast)
{
    const LaneState lane =
        arrangement_of({{clip_of("a", 0, 10000), clip_of("b", 8000, 10000)}}).lanes[0];
    const std::vector<ui::ClipBox> boxes = ui::heard_boxes(lane, {0.0f, 100.0f, 0}, scale_);

    const std::optional<ui::ClipBox> found = ui::box_at(boxes, {90.0f, 50.0f});

    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(lane.clips[found->clip].path, "b");
    EXPECT_FALSE(ui::box_at(boxes, {500.0f, 50.0f}).has_value());
}
