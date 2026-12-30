/**************************************************************************/
/* test_ruler.cpp                                                         */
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
 * @file test_ruler.cpp
 * @brief Tests what the pointer does on the ruler over the lanes.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "ui/ruler.hpp"

namespace
{
    /// @brief Holds a height in the band of the marked stretch and one on the numbers.
    constexpr float K_BAND = 7.0f;
    constexpr float K_NUMBERS = 27.0f;

    /// @brief Holds a ruler at 48 units a beat, whose grid stands 6000 frames apart.
    class Small_Ruler : public TestSupport::TracksPage
    {
        protected:
            /// @brief Reads the marked stretch.
            const RulerSpan& span() const
            {
                return session_.timeline().span();
            }

            ui::TimelineLook look_;
            ui::Ruler ruler_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    ruler_.draw(canvas, 1000.0f, session_.timeline(), look_);
                }};
    };
} // namespace

TEST_F(Small_Ruler, AClickOnTheNumbersTakesTheTapeToTheNearestLine)
{
    screen_.click(ui::Vec2{100.0f, K_NUMBERS});

    // 100 units are 50000 frames, and the nearest sixteenth is at 48000.
    EXPECT_EQ(session_.timeline().transport().position_frames(), 48000u);
}

TEST_F(Small_Ruler, AltLetsThePointerOffTheGrid)
{
    screen_.hold(ImGuiMod_Alt);

    screen_.click(ui::Vec2{100.0f, K_NUMBERS});

    EXPECT_EQ(session_.timeline().transport().position_frames(), 50000u);
}

TEST_F(Small_Ruler, AStretchDrawnForTheFirstTimeLoops)
{
    screen_.drag({96.0f, K_BAND}, {192.0f, K_BAND});

    EXPECT_EQ(span().begin_frame, 48000u);
    EXPECT_EQ(span().end_frame, 96000u);
    EXPECT_TRUE(span().looped);
}

TEST_F(Small_Ruler, AStretchIsDrawnFromTheRightToo)
{
    screen_.drag({192.0f, K_BAND}, {96.0f, K_BAND});

    EXPECT_EQ(span().begin_frame, 48000u);
    EXPECT_EQ(span().end_frame, 96000u);
}

TEST_F(Small_Ruler, AnEdgeOfTheStretchIsDragged)
{
    session_.timeline().set_span({48000, 96000, false, true});

    screen_.drag({192.0f, K_BAND}, {288.0f, K_BAND});

    EXPECT_EQ(span().begin_frame, 48000u);
    EXPECT_EQ(span().end_frame, 144000u);
    EXPECT_TRUE(span().punched);
    EXPECT_FALSE(span().looped);
}

TEST_F(Small_Ruler, TheStretchMovesAsAWhole)
{
    session_.timeline().set_span({48000, 96000, true, false});

    screen_.drag({144.0f, K_BAND}, {192.0f, K_BAND});

    EXPECT_EQ(span().begin_frame, 72000u);
    EXPECT_EQ(span().end_frame, 120000u);
}

TEST_F(Small_Ruler, TheMenuTurnsTheStretchIntoAPunch)
{
    session_.timeline().set_span({48000, 96000, false, false});
    screen_.click(ui::Vec2{144.0f, K_BAND}, ImGuiMouseButton_Right);

    screen_.click("Record only inside");

    EXPECT_TRUE(span().punched);
}

TEST_F(Small_Ruler, TheMenuClearsTheStretch)
{
    session_.timeline().set_span({48000, 96000, true, false});
    screen_.click(ui::Vec2{144.0f, K_BAND}, ImGuiMouseButton_Right);

    screen_.click("Clear the stretch");

    EXPECT_FALSE(span().is_marked());
    EXPECT_FALSE(session_.timeline().transport().has_loop());
}

TEST_F(Small_Ruler, TheRightButtonOnTheNumbersOpensTheSameMenu)
{
    session_.timeline().set_span({48000, 96000, true, false});

    screen_.click(ui::Vec2{300.0f, K_NUMBERS}, ImGuiMouseButton_Right);

    EXPECT_TRUE(screen_.shows("Clear the stretch"));
}
