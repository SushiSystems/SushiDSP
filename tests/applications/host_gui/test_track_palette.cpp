/**************************************************************************/
/* test_track_palette.cpp                                                 */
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
 * @file test_track_palette.cpp
 * @brief Checks that the palette gives every track a visible colour of its own.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <set>

#include <gtest/gtest.h>

#include "track_palette.hpp"

TEST(Small_TrackPalette, EveryEntryIsAnOpaqueColourOfItsOwn)
{
    std::set<ClipLanes::TrackColor> colors;
    for (std::size_t index = 0; index < track_palette_size(); ++index)
    {
        colors.insert(track_palette_color(index));
        EXPECT_EQ(track_palette_color(index) & 0xFFu, 0xFFu);
    }

    EXPECT_EQ(colors.size(), track_palette_size());
}

TEST(Small_TrackPalette, ATrackPastTheLastEntryTakesTheFirstColourAgain)
{
    EXPECT_EQ(track_palette_color(track_palette_size()), track_palette_color(0));
}
