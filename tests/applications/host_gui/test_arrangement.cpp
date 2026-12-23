/**************************************************************************/
/* test_arrangement.cpp                                                   */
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
 * @file test_arrangement.cpp
 * @brief Tests what can be read off an arrangement.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/lane_states.hpp"
#include "arrangement.hpp"

using TestSupport::arrangement_of;
using TestSupport::clip_named;
using TestSupport::clip_of;

TEST(Small_Arrangement, AClipIsFoundByItsId)
{
    const Arrangement arrangement =
        arrangement_of({{clip_of("a", 0, 100)}, {clip_of("b", 0, 100), clip_of("c", 200, 100)}});

    const std::optional<ClipAddress> address =
        address_of(arrangement, clip_named(arrangement, "c").id);

    ASSERT_TRUE(address.has_value());
    EXPECT_EQ(address->lane, 1u);
    EXPECT_EQ(address->index, 1u);
}

TEST(Small_Arrangement, AnIdNoClipHasIsNotFound)
{
    EXPECT_FALSE(address_of(arrangement_of({{clip_of("a", 0, 100)}}), 999).has_value());
}

TEST(Small_Arrangement, AnEmptyLaneHasOneRow)
{
    EXPECT_EQ(layer_count(LaneState{}), 1u);
}

TEST(Small_Arrangement, ALaneHasTheRowsItsClipsLieOn)
{
    const Arrangement arrangement =
        arrangement_of({{clip_of("a", 0, 100), clip_of("b", 0, 100, 1), clip_of("c", 0, 100, 2)}});

    EXPECT_EQ(layer_count(arrangement.lanes[0]), 3u);
}

TEST(Small_Arrangement, TheEndIsWhereTheLastClipEnds)
{
    EXPECT_EQ(arrangement_end(arrangement_of(
                  {{clip_of("a", 0, 5000)}, {clip_of("b", 100, 100), clip_of("c", 4000, 2000)}})),
              6000u);
}
