/**************************************************************************/
/* test_arrangement_view.cpp                                              */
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
 * @file test_arrangement_view.cpp
 * @brief Checks the ruler, the lanes and the question before a track goes.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "audio_import_cache.hpp"
#include "ui/arrangement_view.hpp"

namespace
{
    /// @brief Holds a point on the first lane: right of the headers and under the ruler.
    constexpr ImVec2 K_FIRST_LANE{816.0f, 120.0f};

    /// @brief Holds the page of a session of two tracks.
    class Medium_ArrangementView : public TestSupport::TracksPage
    {
        protected:
            /// @brief Draws the page with the messages over it.
            void draw(const ui::Canvas& canvas)
            {
                view_.draw(canvas, {1440.0f, 760.0f}, desks(), imports_);
                notice_.draw(canvas, {720.0f, 80.0f}, 900.0f);
            }

            /// @brief Puts a clip on the first track and asks for the track to be removed.
            void ask_to_remove_a_full_track()
            {
                place(0, "riff", 0, 9600);
                session_.select(0);
                view_.carry_out(ui::Command::RemoveTrack, desks());
                screen_.show();
            }

            /// @brief Reads where the only clip of the first track begins.
            std::uint64_t first_start() const
            {
                return clips_on(0).at(0).start_frame;
            }

            SushiDSP::host::AudioImportCache import_cache_{"no such folder"};
            SushiDSP::host::AudioImportQueue imports_{import_cache_};
            ui::ArrangementView view_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    draw(canvas);
                }};
    };
} // namespace

TEST_F(Medium_ArrangementView, TheButtonOverTheHeadersAddsATrack)
{
    screen_.click("+ Add track");

    EXPECT_EQ(session_.track_count(), 3u);
}

TEST_F(Medium_ArrangementView, TheMasterStandsLeftOfTheTracks)
{
    EXPECT_LT(screen_.place_of("Program EQ").x, screen_.place_of("+ Add track").x);
}

TEST_F(Medium_ArrangementView, ATrackIsRemovedOnlyAfterItsFilesAreAskedAbout)
{
    ask_to_remove_a_full_track();
    const std::size_t before_the_answer = session_.track_count();

    screen_.click("Lane only");

    EXPECT_EQ(before_the_answer, 2u);
    EXPECT_EQ(session_.track_count(), 1u);
}

TEST_F(Medium_ArrangementView, AnAnswerOfCancelKeepsTheTrack)
{
    ask_to_remove_a_full_track();

    screen_.click("Cancel");

    EXPECT_EQ(session_.track_count(), 2u);
}

TEST_F(Medium_ArrangementView, AFileDroppedOnALaneIsLaidOnTheGridThere)
{
    const std::string path = add_wav("riff.wav", std::vector<float>(4800), 48000.0);

    EXPECT_EQ(view_.take_file(desks(), imports_, path, K_FIRST_LANE), "");

    // 264 units right of the lanes' edge are 132000 frames, five and a half beats.
    ASSERT_EQ(clips_on(0).size(), 1u);
    EXPECT_EQ(first_start(), 132000u);
}

TEST_F(Medium_ArrangementView, AFileDroppedBesideTheLanesIsRefused)
{
    const std::string path = add_wav("riff.wav", std::vector<float>(4800), 48000.0);

    EXPECT_NE(view_.take_file(desks(), imports_, path, {816.0f, 890.0f}), "");

    EXPECT_TRUE(clips_on(0).empty());
}

TEST_F(Medium_ArrangementView, AClipIsDraggedWhereTheLanesAreDrawn)
{
    place(0, "riff", 0, 96000);

    screen_.drag({616.0f, 150.0f}, {664.0f, 150.0f});

    EXPECT_EQ(first_start(), 24000u);
}

TEST_F(Medium_ArrangementView, TheWheelScrollsTheSongAndZoomsItWithControl)
{
    place(0, "riff", 0, 96000);
    screen_.turn_wheel({816.0f, 150.0f}, -1.0f);
    // The clip began at the lanes' left edge, so what was under this point moved out of it.
    screen_.click(ui::Vec2{556.0f, 150.0f});
    screen_.drag({556.0f, 150.0f}, {604.0f, 150.0f});
    const std::uint64_t scrolled = first_start();

    screen_.hold(ImGuiMod_Ctrl);
    screen_.turn_wheel({552.0f, 150.0f}, 3.0f);
    screen_.release(ImGuiMod_Ctrl);
    screen_.drag({556.0f, 150.0f}, {604.0f, 150.0f});

    // 48 units were a beat; after three steps of a quarter each they are about half of one.
    EXPECT_EQ(scrolled, 24000u);
    EXPECT_EQ(first_start(), 36000u);
}

TEST_F(Medium_ArrangementView, TheTakesOfALaneAreShownOnRequest)
{
    const std::string path = add_wav("riff.wav", std::vector<float>(96000), 48000.0);
    ClipPlacement take;
    take.path = path;
    take.length_frames = 96000;
    ASSERT_TRUE(session_.timeline().place_takes(0, {take, take}, error_)) << error_;
    screen_.show();
    const bool shown_at_first = screen_.shows("Take 2");

    screen_.click("+2");

    EXPECT_FALSE(shown_at_first);
    EXPECT_TRUE(screen_.shows("Take 2"));
}

TEST_F(Medium_ArrangementView, ADoubleClickOnAHeaderOpensTheTracksWindow)
{
    const ui::Vec2 under_the_controls{400.0f, 206.0f};
    const bool open_at_first = screen_.shows("Rig without a preset");

    screen_.double_click(under_the_controls);

    EXPECT_FALSE(open_at_first);
    EXPECT_TRUE(screen_.shows("Rig without a preset"));
}

TEST_F(Medium_ArrangementView, AnotherHeaderKeepsTheTracksWindowOpen)
{
    screen_.double_click({400.0f, 206.0f});

    screen_.double_click({330.0f, 330.0f});

    EXPECT_EQ(session_.selected(), 1u);
    EXPECT_TRUE(screen_.shows("Rig without a preset"));
}

TEST_F(Medium_ArrangementView, TheMenuOfALanePutsClipsWhereItWasOpened)
{
    place(0, "riff", 0, 9600);
    view_.carry_out(ui::Command::SelectAll, desks());
    view_.carry_out(ui::Command::Copy, desks());
    // The second lane, 96 units right of the lanes' edge.
    screen_.click(ui::Vec2{648.0f, 280.0f}, ImGuiMouseButton_Right);

    screen_.click("Paste");

    ASSERT_EQ(clips_on(1).size(), 1u);
    EXPECT_EQ(clips_on(1).at(0).start_frame, 48000u);
}

TEST_F(Medium_ArrangementView, TheMenuOfAClipTakesItOffItsLane)
{
    place(0, "riff", 0, 96000);
    screen_.click(ui::Vec2{616.0f, 150.0f}, ImGuiMouseButton_Right);

    screen_.click("Delete");

    EXPECT_TRUE(clips_on(0).empty());
}
