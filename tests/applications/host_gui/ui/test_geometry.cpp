/**************************************************************************/
/* test_geometry.cpp                                                      */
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
 * @file test_geometry.cpp
 * @brief Checks the rectangles and the colors a view is laid out and painted with.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "ui/geometry.hpp"

TEST(Small_Geometry, ARectangleAroundAPointHasItInTheMiddle)
{
    const ui::Rect rect = ui::rect_around({100.0f, 50.0f}, {40.0f, 10.0f});

    EXPECT_EQ(rect.x, 80.0f);
    EXPECT_EQ(rect.y, 45.0f);
    EXPECT_EQ(rect.centre().x, 100.0f);
    EXPECT_EQ(rect.centre().y, 50.0f);
}

TEST(Small_Geometry, ARectangleHoldsItsEdgesAndNothingPastThem)
{
    const ui::Rect rect{10.0f, 20.0f, 30.0f, 40.0f};

    EXPECT_TRUE(rect.holds({10.0f, 20.0f}));
    EXPECT_TRUE(rect.holds({40.0f, 60.0f}));
    EXPECT_FALSE(rect.holds({40.5f, 60.0f}));
    EXPECT_FALSE(rect.holds({10.0f, 19.5f}));
}

TEST(Small_Geometry, AnInsetTakesItsMarginFromEverySide)
{
    const ui::Rect rect = ui::Rect{10.0f, 20.0f, 30.0f, 40.0f}.inset(5.0f);

    EXPECT_EQ(rect.x, 15.0f);
    EXPECT_EQ(rect.y, 25.0f);
    EXPECT_EQ(rect.w, 20.0f);
    EXPECT_EQ(rect.h, 30.0f);
}

TEST(Small_Geometry, OpacityScalesTheAlphaAndLeavesTheColor)
{
    EXPECT_EQ(ui::with_opacity(ui::rgba(10, 20, 30, 200), 0.5f), ui::rgba(10, 20, 30, 100));
}

TEST(Small_Geometry, AMixTakesEveryChannelItsShareOfTheWay)
{
    EXPECT_EQ(ui::mix(ui::rgba(0, 100, 200, 0), ui::rgba(100, 200, 0, 200), 0.25f),
              ui::rgba(25, 125, 150, 50));
}
