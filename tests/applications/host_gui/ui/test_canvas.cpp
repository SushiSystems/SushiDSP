/**************************************************************************/
/* test_canvas.cpp                                                        */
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
 * @file test_canvas.cpp
 * @brief Checks where a canvas puts a point and how it fits a text.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"

namespace
{
    constexpr const char* K_LONG = "A name far too long for its place";
} // namespace

TEST(Small_Canvas, AMovedAndScaledCanvasPutsAPointWhereBothSay)
{
    const ui::Canvas canvas(nullptr, ImVec2(100.0f, 50.0f), 2.0f);

    const ImVec2 at = canvas.moved({10.0f, 5.0f}).scaled(3.0f).at({1.0f, 2.0f});

    EXPECT_FLOAT_EQ(at.x, 100.0f + 2.0f * 10.0f + 6.0f * 1.0f);
    EXPECT_FLOAT_EQ(at.y, 50.0f + 2.0f * 5.0f + 6.0f * 2.0f);
}

TEST(Small_Canvas, AScreenPointConvertsBackToItsPointOnTheCanvas)
{
    const ui::Canvas canvas(nullptr, ImVec2(100.0f, 50.0f), 1.25f);

    const ui::Vec2 back = canvas.from_screen(canvas.at({32.0f, 64.0f}));

    EXPECT_FLOAT_EQ(back.x, 32.0f);
    EXPECT_FLOAT_EQ(back.y, 64.0f);
}

TEST(Small_Canvas, ATextThatFitsIsShownWhole)
{
    bool cut = true;
    const TestSupport::InMemoryScreen screen(
        [&cut](const ui::Canvas& canvas)
        {
            cut = canvas.text_within({20.0f, 20.0f}, 900.0f, K_LONG, {});
        });

    EXPECT_FALSE(cut);
    EXPECT_TRUE(screen.shows(K_LONG));
}

TEST(Small_Canvas, ATextTooWideForItsPlaceEndsInDots)
{
    bool cut = false;
    const TestSupport::InMemoryScreen screen(
        [&cut](const ui::Canvas& canvas)
        {
            cut = canvas.text_within({20.0f, 20.0f}, 80.0f, K_LONG, {});
        });

    EXPECT_TRUE(cut);
    EXPECT_FALSE(screen.shows(K_LONG));
    EXPECT_TRUE(screen.shows("..."));
}

TEST(Small_Canvas, ACentredTextStandsRoundItsPosition)
{
    const TestSupport::InMemoryScreen screen(
        [](const ui::Canvas& canvas)
        {
            canvas.text({400.0f, 300.0f}, "level",
                        {ui::FontFace::Regular, 15.5f, ui::rgba(255, 255, 255), ui::Align::Centre});
        });

    EXPECT_NEAR(screen.place_of("level").x, 400.0f, 1.5f);
}
