/**************************************************************************/
/* test_lane_layout.cpp                                                   */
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
 * @file test_lane_layout.cpp
 * @brief Tests where the lanes and their takes stand.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "ui/lane_layout.hpp"

using ui::LaneRow;

TEST(Small_LaneLayout, TheLanesShareTheHeight)
{
    const std::vector<LaneRow> lanes = ui::lay_out_lanes({0, 0, 0}, 330.0f);

    // Three gaps of 2 leave 324 units for three lanes.
    ASSERT_EQ(lanes.size(), 3u);
    EXPECT_FLOAT_EQ(lanes[0].clip_height, 108.0f);
    EXPECT_FLOAT_EQ(lanes[1].top, 110.0f);
    EXPECT_FLOAT_EQ(lanes[2].top, 220.0f);
}

TEST(Small_LaneLayout, ALaneIsNeitherSquashedNorBlownUp)
{
    EXPECT_FLOAT_EQ(ui::lay_out_lanes(std::vector<std::uint32_t>(8, 0), 300.0f)[0].clip_height,
                    ui::K_LEAST_LANE);
    EXPECT_FLOAT_EQ(ui::lay_out_lanes({0}, 900.0f)[0].clip_height, ui::K_MOST_LANE);
}

TEST(Small_LaneLayout, OpenTakesPushTheNextLaneDown)
{
    const std::vector<LaneRow> lanes = ui::lay_out_lanes({2, 0}, 900.0f);

    EXPECT_FLOAT_EQ(lanes[1].top, ui::K_MOST_LANE + 2.0f * ui::K_TAKE_HEIGHT + ui::K_LANE_GAP);
    EXPECT_FLOAT_EQ(ui::height_of(lanes),
                    lanes[1].top + ui::K_MOST_LANE + ui::K_LANE_GAP);
}

TEST(Small_LaneLayout, APointNamesItsLaneAndNoneBetweenTwo)
{
    const std::vector<LaneRow> lanes = ui::lay_out_lanes({0, 0}, 900.0f);

    EXPECT_EQ(ui::lane_at(lanes, 10.0f), std::optional<std::size_t>(0));
    EXPECT_EQ(ui::lane_at(lanes, ui::K_MOST_LANE + 1.0f), std::nullopt);
    EXPECT_EQ(ui::lane_at(lanes, lanes[1].top), std::optional<std::size_t>(1));
    EXPECT_EQ(ui::lane_at(lanes, -1.0f), std::nullopt);
}

TEST(Small_LaneLayout, APointOutsideEveryLaneHasANearestOne)
{
    const std::vector<LaneRow> lanes = ui::lay_out_lanes({0, 0}, 900.0f);

    EXPECT_EQ(ui::nearest_lane(lanes, -50.0f), 0u);
    EXPECT_EQ(ui::nearest_lane(lanes, 5000.0f), 1u);
}

TEST(Small_LaneLayout, TheLastTakeLiesRightUnderTheClips)
{
    const LaneRow lane{0.0f, 100.0f, 3};

    EXPECT_FLOAT_EQ(ui::take_top(lane, 2), 100.0f);
    EXPECT_FLOAT_EQ(ui::take_top(lane, 0), 100.0f + 2.0f * ui::K_TAKE_HEIGHT);
    EXPECT_EQ(ui::take_at(lane, 105.0f), std::optional<std::uint32_t>(2));
    EXPECT_EQ(ui::take_at(lane, 50.0f), std::nullopt);
}
