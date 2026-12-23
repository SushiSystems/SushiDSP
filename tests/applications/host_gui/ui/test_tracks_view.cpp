/**************************************************************************/
/* test_tracks_view.cpp                                                   */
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
 * @file test_tracks_view.cpp
 * @brief Checks where a dropped file goes and what becomes of a refused import.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "ui/tracks_view.hpp"

namespace
{
    /// @brief Holds the page of the tracks.
    class Medium_TracksView : public TestSupport::TracksPage
    {
        protected:
            ui::TracksView view_{"no such folder"};
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    view_.draw(canvas, {1440.0f, 700.0f}, desks());
                }};
    };
} // namespace

TEST_F(Medium_TracksView, AFileDroppedOnALaneOfTheOpenPageIsPlaced)
{
    const std::string path = add_wav("riff.wav", std::vector<float>(4800), 48000.0);

    EXPECT_EQ(view_.take_file(desks(), {path, 700.0, 120.0}, true), "");

    EXPECT_EQ(clips_on(0).size(), 1u);
}

TEST_F(Medium_TracksView, AFileDroppedWhileThePageIsClosedIsRefused)
{
    const std::string path = add_wav("riff.wav", std::vector<float>(4800), 48000.0);

    EXPECT_NE(view_.take_file(desks(), {path, 700.0, 120.0}, false), "");

    EXPECT_TRUE(clips_on(0).empty());
}

TEST_F(Medium_TracksView, AKeysCommandReachesTheLanes)
{
    place(0, "riff", 0, 9600);
    session_.timeline().transport().seek(4800);

    view_.carry_out(ui::Command::Split, desks());

    EXPECT_EQ(clips_on(0).size(), 2u);
}
