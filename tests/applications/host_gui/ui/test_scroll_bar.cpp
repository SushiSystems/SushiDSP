/**************************************************************************/
/* test_scroll_bar.cpp                                                    */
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
 * @file test_scroll_bar.cpp
 * @brief Tests how the bar under the lanes scrolls them.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/scroll_bar.hpp"

namespace
{
    /// @brief Holds a bar over a view that shows 50000 of a song's 150000 frames.
    class Small_ScrollBar : public ::testing::Test
    {
        protected:
            Small_ScrollBar()
            {
                scale_.set_pixels_per_frame(0.01);
            }

            ui::TimelineScale scale_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    ui::draw_scroll_bar(canvas, {0.0f, 100.0f, 500.0f, 13.0f}, scale_, 150000);
                }};
    };
} // namespace

TEST_F(Small_ScrollBar, DraggingTheHandleScrollsInProportion)
{
    // The handle is a quarter of the bar, so it travels 375 units over the song.
    screen_.drag({60.0f, 106.0f}, {185.0f, 106.0f});

    EXPECT_NEAR(static_cast<double>(scale_.scroll_frames()), 50000.0, 10.0);
}

TEST_F(Small_ScrollBar, TheHandleStopsAtTheBeginning)
{
    scale_.set_scroll_frames(10000);

    screen_.drag({160.0f, 106.0f}, {0.0f, 106.0f});

    EXPECT_EQ(scale_.scroll_frames(), 0u);
}
