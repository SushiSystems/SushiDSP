/**************************************************************************/
/* test_clip_painter.cpp                                                  */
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
 * @file test_clip_painter.cpp
 * @brief Tests what a clip shows of its file.
 * @author Mustafa Garip & Sushi Systems
 */

#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/lane_states.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/clip_painter.hpp"
#include "ui/theme.hpp"

namespace
{
    constexpr ui::Color K_WAVE = ui::rgba(201, 102, 3);

    /// @brief Holds a clip 400 units wide and what is known of its file.
    class Small_ClipPainter : public ::testing::Test
    {
        protected:
            Small_ClipPainter()
            {
                scale_.set_pixels_per_frame(0.01);
                take_.state = TakeState::Ready;
            }

            /// @brief Draws the clip.
            void draw(const ui::Canvas& canvas) const
            {
                ui::ClipLook look;
                look.color = ui::rgba(80, 120, 160);
                look.take = &take_;
                ui::draw_clip(canvas, clip_, {0, {100.0f, 100.0f, 400.0f, 120.0f}, 0, true, true},
                              {0.0f, 1000.0f}, scale_, look);
            }

            ClipPlacement clip_ = TestSupport::clip_of("takes/riff.wav", 0, 40000);
            StoredTake take_;
            ui::TimelineScale scale_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    draw(canvas);
                }};
    };
} // namespace

TEST_F(Small_ClipPainter, AClipIsNamedAfterItsFile)
{
    EXPECT_EQ(ui::clip_name(clip_), "riff");
    EXPECT_TRUE(screen_.shows("riff"));
}

TEST_F(Small_ClipPainter, AMissingFileIsSaidOnTheClip)
{
    take_.state = TakeState::Missing;

    screen_.show();

    EXPECT_TRUE(screen_.shows("file missing"));
}

TEST_F(Small_ClipPainter, AFileOnItsWayIsSaidOnTheClip)
{
    take_.state = TakeState::Reading;

    screen_.show();

    EXPECT_TRUE(screen_.shows("reading"));
}

TEST_F(Small_ClipPainter, ALevelOtherThanUnityStandsBesideTheName)
{
    clip_.level_db = -6.0f;

    screen_.show();

    EXPECT_TRUE(screen_.shows("-6.0 dB"));
}

TEST(Small_WaveDrawing, OnlyThePartInViewIsDrawn)
{
    const std::vector<float> samples(4000, 0.5f);
    WavePeaks peaks;
    peaks.append(samples.data(), nullptr, samples.size());
    ui::Vec2 visible{0.0f, 1000.0f};
    TestSupport::InMemoryScreen screen(
        [&peaks, &visible](const ui::Canvas& canvas)
        {
            ui::draw_wave(canvas, {100.0f, 100.0f, 400.0f, 60.0f}, visible,
                          {peaks, 0, 10.0, 1.0f}, K_WAVE);
        });
    const bool in_view = screen.paints(K_WAVE);

    visible = {600.0f, 1000.0f};
    screen.show();

    EXPECT_TRUE(in_view);
    EXPECT_FALSE(screen.paints(K_WAVE));
}
