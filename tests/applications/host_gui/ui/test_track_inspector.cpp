/**************************************************************************/
/* test_track_inspector.cpp                                               */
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
 * @file test_track_inspector.cpp
 * @brief Tests the panel of the selected track.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "ui/track_inspector.hpp"

namespace
{
    constexpr float K_HEIGHT = 700.0f;

    /// @brief Holds the middles of the two buttons under the track's name, whose captions the test
    /// font is too wide for.
    constexpr ui::Vec2 K_OPEN_THE_RIG{66.0f, 74.0f};
    constexpr ui::Vec2 K_RIG_SWITCH{157.0f, 74.0f};

    /// @brief Holds the panel over the first of two tracks.
    class Small_TrackInspector : public TestSupport::TracksPage
    {
        protected:
            Small_TrackInspector()
            {
                session_.select(0);
                screen_.show();
            }

            /// @brief Draws the panel and the messages.
            void draw(const ui::Canvas& canvas)
            {
                SessionTimeline& timeline = session_.timeline();
                const std::optional<std::size_t> asked = inspector_.draw(
                    canvas, {ui::TrackInspector::K_WIDTH, K_HEIGHT},
                    {session_, timeline, timeline, freezer_, editor_, 48000.0, notice_, page_},
                    0.0f);
                removed_ = asked.has_value() ? asked : removed_;
                notice_.draw(canvas, {720.0f, 80.0f}, 900.0f);
            }

            ui::LaneEditor editor_;
            ui::TrackInspector inspector_;
            std::optional<std::size_t> removed_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    draw(canvas);
                }};
    };
} // namespace

TEST_F(Small_TrackInspector, TheRigIsOneClickAway)
{
    screen_.click(K_OPEN_THE_RIG);

    EXPECT_EQ(page_, ui::Page::Gear);
}

TEST_F(Small_TrackInspector, TheRigIsSwitchedOffAndOn)
{
    screen_.click(K_RIG_SWITCH);
    const bool switched_off = session_.strip(0).rig_bypassed;

    screen_.click(K_RIG_SWITCH);

    EXPECT_TRUE(switched_off);
    EXPECT_FALSE(session_.strip(0).rig_bypassed);
}

TEST_F(Small_TrackInspector, FreezingAnEmptyTrackSaysWhyNot)
{
    screen_.click("Freeze");

    EXPECT_TRUE(screen_.shows("This track holds no clip to freeze."));
}

TEST_F(Small_TrackInspector, RemovingIsAskedForAndNotDone)
{
    screen_.click("Remove the track");

    EXPECT_EQ(removed_, std::optional<std::size_t>(0));
    EXPECT_EQ(session_.track_count(), 2u);
}

TEST_F(Small_TrackInspector, TheLastTrackCannotBeRemoved)
{
    session_.remove_track(1, false, error_);

    screen_.show();

    EXPECT_FALSE(screen_.shows("Remove the track"));
}

TEST_F(Small_TrackInspector, TheLevelOfASelectedClipIsDraggedInOneStepOfUndo)
{
    editor_.select({place(0, "riff", 0, 9600)});
    screen_.show();
    const float level = screen_.place_of("+0.0 dB").y + 19.0f;

    // The slider runs from -36 to 12 dB, so 0 dB stands at three quarters of it.
    screen_.drag({146.0f, level}, {100.0f, level});
    const float dragged = clips_on(0).at(0).level_db;
    session_.timeline().undo();

    EXPECT_LT(dragged, -6.0f);
    EXPECT_EQ(clips_on(0).at(0).level_db, 0.0f);
}
