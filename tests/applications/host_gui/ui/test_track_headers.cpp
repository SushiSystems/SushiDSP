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
    /// @brief Points at the first switch of the strip.
    constexpr ui::Vec2 K_RECORD_HERE{14.0f, 49.0f};

    /// @brief Points at the header under its last row of controls.
    constexpr ui::Vec2 K_BESIDE_THE_CONTROLS{60.0f, 96.0f};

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
                const ui::TrackHeaders::Answer answer = headers_.draw(
                    canvas, {0.0f, 0.0f, 300.0f, height_}, {session_, session_.timeline(), freezer_},
                    1, 0.0f, {takes_, false});
                asked_ = answer.command.has_value() ? answer.command : asked_;
                wants_menu_ = wants_menu_ || answer.wants_menu;
                ui::TrackHeaders::draw_takes(canvas, 300.0f, {0.0f, 100.0f, takes_},
                                             session_.timeline(), 1);
            }

            std::uint32_t takes_ = 1;
            float height_ = 100.0f;
            std::optional<ui::Command> asked_;
            bool wants_menu_ = false;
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

    screen_.click(K_RECORD_HERE);

    EXPECT_EQ(session_.timeline().record_track(), std::optional<std::size_t>(1));
    EXPECT_EQ(session_.selected(), 1u);
}

TEST_F(Small_TrackHeaders, AClickBesideTheControlsSelectsTheTrack)
{
    session_.select(0);

    screen_.click(K_BESIDE_THE_CONTROLS);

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
    EXPECT_EQ(asked_, std::optional<ui::Command>(ui::Command::ShowTakes));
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

TEST_F(Small_TrackHeaders, ADoubleClickAsksForTheTracksWindow)
{
    session_.select(0);

    screen_.double_click(K_BESIDE_THE_CONTROLS);

    EXPECT_EQ(asked_, std::optional<ui::Command>(ui::Command::TrackSettings));
    EXPECT_EQ(session_.selected(), 1u);
}

TEST_F(Small_TrackHeaders, TheRightButtonAsksForTheTracksMenu)
{
    session_.select(0);

    screen_.click(K_BESIDE_THE_CONTROLS, ImGuiMouseButton_Right);

    EXPECT_TRUE(wants_menu_);
    EXPECT_EQ(session_.selected(), 1u);
}

TEST_F(Small_TrackHeaders, TheBalanceIsTurnedInTheHeader)
{
    screen_.drag({118.0f, 49.0f}, {118.0f, 19.0f});

    EXPECT_GT(session_.strip(1).pan, 0.0f);
    EXPECT_EQ(session_.strip(0).pan, 0.0f);
}

TEST_F(Small_TrackHeaders, AButtonToTheRigSelectsItsTrack)
{
    session_.select(0);

    screen_.click("Freeze");

    EXPECT_EQ(asked_, std::optional<ui::Command>(ui::Command::Freeze));
    EXPECT_EQ(session_.selected(), 1u);
}

TEST_F(Small_TrackHeaders, TheRigIsSwitchedByTheButtonThatSaysHowItStands)
{
    const bool on = screen_.shows("Rig on");

    screen_.click("Rig on");

    EXPECT_TRUE(on);
    EXPECT_EQ(asked_, std::optional<ui::Command>(ui::Command::RigSwitch));
}

TEST_F(Small_TrackHeaders, ALowHeaderLeavesTheRigToTheWindow)
{
    height_ = 70.0f;

    screen_.show();

    EXPECT_FALSE(screen_.shows("Freeze"));
    EXPECT_TRUE(screen_.shows("0.0 dB"));
}
