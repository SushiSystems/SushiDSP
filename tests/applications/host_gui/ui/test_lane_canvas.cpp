/**************************************************************************/
/* test_lane_canvas.cpp                                                   */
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
 * @file test_lane_canvas.cpp
 * @brief Tests what the pointer does to the clips on the lanes.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "ui/lane_canvas.hpp"
#include "ui/theme.hpp"

namespace
{
    using Wish = ui::LaneCanvas::Wish;

    /// @brief Holds the frames of a clip 192 units wide, four beats at 48 units each.
    constexpr std::size_t K_FOUR_BEATS = 96000;

    /// @brief Holds the lanes of two tracks, each 128 units high, on a grid of 6000 frames.
    class Small_LaneCanvas : public TestSupport::TracksPage
    {
        protected:
            /// @brief Draws the lanes, the first with its takes when they are open.
            void draw(const ui::Canvas& canvas)
            {
                SessionTimeline& timeline = session_.timeline();
                const std::uint32_t takes = shows_takes_ ? 2 : 0;
                const ui::LaneCanvas::Answer answer = lanes_.draw(
                    canvas, {1000.0f, 600.0f}, ui::lay_out_lanes({takes, 0}, 600.0f), look_,
                    {session_, timeline, timeline, timeline, timeline.recorder(), editor_});
                if (answer.wish != Wish::None)
                {
                    wish_ = answer.wish;
                    frame_ = answer.frame;
                }
            }

            bool shows_takes_ = false;
            Wish wish_ = Wish::None;
            std::uint64_t frame_ = 0;
            ui::TimelineLook look_;
            ui::LaneEditor editor_;
            ui::LaneCanvas lanes_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    draw(canvas);
                }};
    };
} // namespace

TEST_F(Small_LaneCanvas, AClipCarriesTheNameOfItsFile)
{
    place(0, "riff", 0, K_FOUR_BEATS);

    screen_.show();

    EXPECT_TRUE(screen_.shows("riff"));
}

TEST_F(Small_LaneCanvas, AClickSelectsAClipAndItsTrack)
{
    const std::uint64_t clip = place(1, "riff", 0, K_FOUR_BEATS);
    session_.select(0);

    screen_.click(ui::Vec2{60.0f, 200.0f});

    EXPECT_EQ(editor_.selection(), ClipSelection{clip});
    EXPECT_EQ(session_.selected(), 1u);
}

TEST_F(Small_LaneCanvas, ShiftAddsAClipToTheSelection)
{
    const std::uint64_t first = place(0, "riff", 0, K_FOUR_BEATS);
    const std::uint64_t second = place(1, "solo", 0, K_FOUR_BEATS);
    screen_.click(ui::Vec2{60.0f, 64.0f});

    screen_.hold(ImGuiMod_Shift);
    screen_.click(ui::Vec2{60.0f, 200.0f});

    EXPECT_EQ(editor_.selection(), (ClipSelection{first, second}));
}

TEST_F(Small_LaneCanvas, AClickOnAnEmptyLaneSelectsNothing)
{
    editor_.select({place(0, "riff", 0, K_FOUR_BEATS)});

    screen_.click(ui::Vec2{600.0f, 64.0f});

    EXPECT_TRUE(editor_.selection().empty());
}

TEST_F(Small_LaneCanvas, ADragOverEmptyLanesSelectsWhatItTouches)
{
    const std::uint64_t first = place(0, "riff", 0, K_FOUR_BEATS);
    const std::uint64_t second = place(1, "solo", 0, K_FOUR_BEATS);

    screen_.drag({400.0f, 240.0f}, {100.0f, 20.0f});

    EXPECT_EQ(editor_.selection(), (ClipSelection{first, second}));
}

TEST_F(Small_LaneCanvas, ADraggedClipLandsOnTheGridInOneStepOfUndo)
{
    place(0, "riff", 0, K_FOUR_BEATS);

    screen_.drag({60.0f, 64.0f}, {110.0f, 64.0f});
    const std::uint64_t landed = clips_on(0).at(0).start_frame;
    session_.timeline().undo();

    // 50 units are 25000 frames, and the nearest sixteenth is at 24000.
    EXPECT_EQ(landed, 24000u);
    EXPECT_EQ(clips_on(0).at(0).start_frame, 0u);
}

TEST_F(Small_LaneCanvas, AClipIsDraggedToAnotherLane)
{
    place(0, "riff", 0, K_FOUR_BEATS);

    screen_.drag({60.0f, 64.0f}, {60.0f, 200.0f});

    EXPECT_TRUE(clips_on(0).empty());
    EXPECT_EQ(clips_on(1).size(), 1u);
}

TEST_F(Small_LaneCanvas, AnEdgeTrimsItsClip)
{
    place(0, "riff", 0, K_FOUR_BEATS);

    screen_.drag({190.0f, 80.0f}, {142.0f, 80.0f});

    EXPECT_EQ(clips_on(0).at(0).length_frames, K_FOUR_BEATS - 24000u);
}

TEST_F(Small_LaneCanvas, ACornerFadesItsClip)
{
    place(0, "riff", 0, K_FOUR_BEATS);

    screen_.drag({190.0f, 8.0f}, {142.0f, 8.0f});

    EXPECT_EQ(clips_on(0).at(0).fade_out_frames, 24000u);
    EXPECT_EQ(clips_on(0).at(0).length_frames, K_FOUR_BEATS);
}

TEST_F(Small_LaneCanvas, ADragAlongATakeHasThatStretchOfItHeard)
{
    const std::string path = add_wav("riff.wav", std::vector<float>(K_FOUR_BEATS), 48000.0);
    ClipPlacement take;
    take.path = path;
    take.length_frames = K_FOUR_BEATS;
    ASSERT_TRUE(session_.timeline().place_takes(0, {take, take}, error_)) << error_;
    shows_takes_ = true;
    screen_.show();

    // Under the clips the last take is drawn first, so the second row is take one.
    const float first_take = ui::K_MOST_LANE + 1.5f * ui::K_TAKE_HEIGHT;
    screen_.drag({48.0f, first_take}, {96.0f, first_take});

    const std::vector<HeardStretch>& choices =
        session_.timeline().arrangement().lanes[0].choices;
    ASSERT_EQ(choices.size(), 1u);
    EXPECT_EQ(choices[0].begin_frame, 24000u);
    EXPECT_EQ(choices[0].end_frame, 48000u);
    EXPECT_EQ(choices[0].layer, 0u);
}

TEST_F(Small_LaneCanvas, TheRightButtonOnAClipSelectsItAndAsksForItsMenu)
{
    const std::uint64_t clip = place(0, "riff", 0, K_FOUR_BEATS);

    screen_.click(ui::Vec2{60.0f, 64.0f}, ImGuiMouseButton_Right);

    EXPECT_EQ(wish_, Wish::ClipMenu);
    EXPECT_EQ(editor_.selection(), ClipSelection{clip});
}

TEST_F(Small_LaneCanvas, TheRightButtonOnAnEmptyLaneAsksForTheMenuOfThatPlace)
{
    session_.select(0);

    screen_.click(ui::Vec2{96.0f, 200.0f}, ImGuiMouseButton_Right);

    EXPECT_EQ(wish_, Wish::LaneMenu);
    EXPECT_EQ(frame_, 48000u);
    EXPECT_EQ(session_.selected(), 1u);
}

TEST_F(Small_LaneCanvas, ADoubleClickOnAClipAsksForItsWindow)
{
    place(0, "riff", 0, K_FOUR_BEATS);

    screen_.double_click({60.0f, 64.0f});

    EXPECT_EQ(wish_, Wish::ClipWindow);
}
