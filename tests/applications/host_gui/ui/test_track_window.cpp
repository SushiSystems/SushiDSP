/**************************************************************************/
/* test_track_window.cpp                                                  */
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
 * @file test_track_window.cpp
 * @brief Tests the window with the whole strip of the selected track.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "ui/track_window.hpp"

namespace
{
    using ui::Command;

    /// @brief Holds the window over the first of two tracks.
    class Small_TrackWindow : public TestSupport::TracksPage
    {
        protected:
            Small_TrackWindow()
            {
                session_.select(0);
                screen_.show();
            }

            /// @brief Draws the window while it is open.
            void draw(const ui::Canvas& canvas)
            {
                if (!is_open_)
                {
                    return;
                }
                const std::optional<Command> asked =
                    window_.draw(canvas, {200.0f, 100.0f},
                                 {session_, session_.timeline(), freezer_}, 0.0f, is_open_);
                asked_ = asked.has_value() ? asked : asked_;
            }

            bool is_open_ = true;
            ui::TrackWindow window_;
            std::optional<Command> asked_;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    draw(canvas);
                                                }};
    };
} // namespace

TEST_F(Small_TrackWindow, AButtonAsksForItsCommand)
{
    screen_.click("Freeze");
    const std::optional<Command> first = asked_;

    screen_.click("Remove the track");

    EXPECT_EQ(first, std::optional<Command>(Command::Freeze));
    EXPECT_EQ(asked_, std::optional<Command>(Command::RemoveTrack));
}

TEST_F(Small_TrackWindow, TheLastTrackCannotBeRemoved)
{
    session_.remove_track(1, false, error_);

    screen_.show();

    EXPECT_FALSE(screen_.shows("Remove the track"));
}

TEST_F(Small_TrackWindow, TheLevelIsTypedOnItsNumber)
{
    screen_.double_click(screen_.place_of("0.0 dB"));

    screen_.type("-6");
    screen_.press(ImGuiKey_Enter);

    EXPECT_FLOAT_EQ(session_.strip(0).level_db, -6.0f);
}

TEST_F(Small_TrackWindow, ItFollowsTheSelectedTrack)
{
    session_.timeline().set_track_name(1, "Solo");
    session_.select(1);

    screen_.show();

    EXPECT_TRUE(screen_.shows("Solo"));
}
