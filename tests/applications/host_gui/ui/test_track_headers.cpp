/**************************************************************************/
/* test_track_headers.cpp                                                 */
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
 * @file test_track_headers.cpp
 * @brief Checks that a header edits the track it stands for.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "ui/track_headers.hpp"

namespace
{
    /// @brief Holds the header of the second of two tracks with its takes under it.
    class Small_TrackHeaders : public TestSupport::TracksPage
    {
        protected:
            Small_TrackHeaders()
            {
                screen_.show();
            }

            /// @brief Draws the header and the names of the takes.
            void draw(const ui::Canvas& canvas)
            {
                const bool asked = headers_.draw(canvas, {0.0f, 0.0f, 232.0f, 100.0f},
                                                 {session_, session_.timeline(), freezer_}, 1,
                                                 0.0f, {takes_, false});
                asked_ += asked ? 1 : 0;
                ui::TrackHeaders::draw_takes(canvas, 232.0f, {0.0f, 100.0f, takes_},
                                             session_.timeline(), 1);
            }

            std::uint32_t takes_ = 1;
            int asked_ = 0;
            ui::TrackHeaders headers_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    draw(canvas);
                }};
    };
} // namespace

TEST_F(Small_TrackHeaders, MuteSilencesItsTrackAlone)
{
    screen_.click("M");

    EXPECT_TRUE(session_.strip(1).muted);
    EXPECT_FALSE(session_.strip(0).muted);
}

TEST_F(Small_TrackHeaders, ArmingATrackSelectsItsRig)
{
    session_.select(0);

    screen_.click("R");

    EXPECT_EQ(session_.timeline().record_track(), std::optional<std::size_t>(1));
    EXPECT_EQ(session_.selected(), 1u);
}

TEST_F(Small_TrackHeaders, AClickBesideTheControlsSelectsTheTrack)
{
    session_.select(0);

    screen_.click(ui::Vec2{60.0f, 85.0f});

    EXPECT_EQ(session_.selected(), 1u);
}

TEST_F(Small_TrackHeaders, TheStripIsPaintedInTheTracksOwnColour)
{
    session_.timeline().set_track_color(1, ui::rgba(12, 34, 56));

    screen_.show();

    EXPECT_TRUE(screen_.paints(ui::rgba(12, 34, 56)));
}

TEST_F(Small_TrackHeaders, ALaneOfOneTakeOffersNoneToShow)
{
    const bool offered = screen_.shows("+1");
    takes_ = 3;
    screen_.show();

    screen_.click("+3");

    EXPECT_FALSE(offered);
    EXPECT_EQ(asked_, 1);
}

TEST_F(Small_TrackHeaders, AClickedTakeIsHeardThroughout)
{
    const std::string path = add_wav("riff.wav", std::vector<float>(9600), 48000.0);
    ClipPlacement take;
    take.path = path;
    take.length_frames = 9600;
    ASSERT_TRUE(session_.timeline().place_takes(1, {take, take}, error_)) << error_;
    takes_ = 2;
    screen_.show();

    screen_.click("Take 1");

    const std::vector<HeardStretch>& choices =
        session_.timeline().arrangement().lanes[1].choices;
    ASSERT_EQ(choices.size(), 1u);
    EXPECT_EQ(choices[0].layer, 0u);
    EXPECT_EQ(choices[0].end_frame, 9600u);
}
