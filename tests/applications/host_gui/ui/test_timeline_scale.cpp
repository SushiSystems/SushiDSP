/**************************************************************************/
/* test_timeline_scale.cpp                                                */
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
 * @file test_timeline_scale.cpp
 * @brief Tests the frame-to-pixel mapping and snapping of TimelineScale.
 * @author Mustafa Garip
 */

#include <cstdint>

#include <gtest/gtest.h>

#include "ui/timeline_scale.hpp"

TEST(Small_TimelineScale, TimelineScaleRoundTripsAFrameThroughAPixel)
{
    ui::TimelineScale scale;
    scale.set_pixels_per_frame(0.01);
    scale.set_scroll_frames(48000u);

    EXPECT_FLOAT_EQ(scale.x_of(50000u), 20.0f);
    EXPECT_EQ(scale.frame_of_x(20.0f), 50000u);
    EXPECT_EQ(scale.frame_of_x(scale.x_of(123400u)), 123400u);
}

TEST(Small_TimelineScale, TimelineScalePutsTheScrollOriginAtXZero)
{
    ui::TimelineScale scale;
    scale.set_pixels_per_frame(0.01);
    scale.set_scroll_frames(96000u);

    EXPECT_FLOAT_EQ(scale.x_of(96000u), 0.0f);
    EXPECT_EQ(scale.frame_of_x(0.0f), 96000u);
    EXPECT_EQ(scale.scroll_frames(), 96000u);
}

TEST(Small_TimelineScale, TimelineScaleDoesNotUnderflowBeforeFrameZero)
{
    ui::TimelineScale scale;
    scale.set_pixels_per_frame(0.01);
    scale.set_scroll_frames(0u);

    EXPECT_EQ(scale.frame_of_x(-1.0f), 0u);
    EXPECT_EQ(scale.frame_of_x(-100000.0f), 0u);

    scale.set_scroll_frames(1000u);
    EXPECT_EQ(scale.frame_of_x(-1000.0f), 0u); // 1000 frames of scroll, 100000 frames left
}

TEST(Small_TimelineScale, ZoomingKeepsTheFrameUnderThePointer)
{
    ui::TimelineScale scale;
    scale.set_pixels_per_frame(0.01);
    scale.set_scroll_frames(48000u);
    const std::uint64_t under = scale.frame_of_x(300.0f);

    ui::zoom_about(scale, 300.0f, 2.0);

    EXPECT_DOUBLE_EQ(scale.pixels_per_frame(), 0.02);
    // Rounding the scroll to a frame moves the point by less than a frame.
    EXPECT_NEAR(scale.x_of(under), 300.0f, 0.03f);
}

TEST(Small_TimelineScale, ZoomingStopsAtItsLimits)
{
    ui::TimelineScale scale;

    ui::zoom_about(scale, 0.0f, 1.0e9);
    const double nearest = scale.pixels_per_frame();
    ui::zoom_about(scale, 0.0f, 2.0);

    EXPECT_EQ(scale.pixels_per_frame(), nearest);
}

TEST(Small_TimelineScale, ScrollingStopsAtTheBeginning)
{
    ui::TimelineScale scale;
    scale.set_pixels_per_frame(0.01);

    ui::scroll_by(scale, 100.0f);
    EXPECT_EQ(scale.scroll_frames(), 10000u);
    ui::scroll_by(scale, -500.0f);

    EXPECT_EQ(scale.scroll_frames(), 0u);
}

TEST(Small_TimelineScale, ShowingTheFirstFramesFillsTheWidthWithThem)
{
    ui::TimelineScale scale;
    scale.set_scroll_frames(48000u);

    ui::show_first(scale, 1000000u, 500.0f);

    EXPECT_FLOAT_EQ(scale.x_of(0u), 0.0f);
    EXPECT_FLOAT_EQ(scale.x_of(1000000u), 500.0f);
}

TEST(Small_TimelineScale, AFrameIsBroughtIntoViewOnlyWhenItIsOutOfIt)
{
    ui::TimelineScale scale;
    scale.set_pixels_per_frame(0.01);

    ui::bring_into_view(scale, 50000u, 1000.0f);
    EXPECT_EQ(scale.scroll_frames(), 0u);
    ui::bring_into_view(scale, 500000u, 1000.0f);

    EXPECT_GT(scale.x_of(500000u), 0.0f);
    EXPECT_LT(scale.x_of(500000u), 200.0f);
}
