/**************************************************************************/
/* test_strip_controls.cpp                                                */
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
 * @file test_strip_controls.cpp
 * @brief Tests the switches and the colours of a track.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>
#include <imgui.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "track_palette.hpp"
#include "ui/strip_controls.hpp"

namespace
{
    /// @brief Holds the controls of the second of two tracks, the first being selected.
    class Small_StripControls : public TestSupport::TracksPage
    {
        protected:
            Small_StripControls()
            {
                session_.select(0);
            }

            /// @brief Draws the four switches and the menu of the colours.
            void draw(const ui::Canvas& canvas)
            {
                ui::draw_track_switches(canvas, {100.0f, 100.0f, 90.0f, 24.0f}, session_,
                                        session_.timeline(), 1);
                if (opens_colors_)
                {
                    ImGui::OpenPopup("colors");
                    opens_colors_ = false;
                }
                ui::draw_color_menu(canvas, {100.0f, 200.0f, 20.0f, 20.0f}, session_.timeline(), 1);
            }

            bool opens_colors_ = false;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    draw(canvas);
                }};
    };
} // namespace

TEST_F(Small_StripControls, RecordArmsItsTrackAndSelectsIt)
{
    screen_.click("R");

    EXPECT_EQ(session_.timeline().record_track(), std::optional<std::size_t>(1));
    EXPECT_EQ(session_.selected(), 1u);
}

TEST_F(Small_StripControls, ASecondClickDisarmsTheTrack)
{
    screen_.click("R");

    screen_.click(ui::Vec2{114.0f, 112.0f});

    EXPECT_EQ(session_.timeline().record_track(), std::nullopt);
}

TEST_F(Small_StripControls, MuteAndSoloChangeTheirOwnTrackAlone)
{
    screen_.click("M");
    screen_.click("S");

    EXPECT_TRUE(session_.strip(1).muted);
    EXPECT_TRUE(session_.strip(1).soloed);
    EXPECT_FALSE(session_.strip(0).muted);
    EXPECT_FALSE(session_.strip(0).soloed);
}

TEST_F(Small_StripControls, ThePowerSwitchesItsOwnTrackOffAndLeavesItsMute)
{
    // The second of the four switches, each 20.25 wide with 3 between them.
    screen_.click(ui::Vec2{133.0f, 112.0f});

    EXPECT_TRUE(session_.strip(1).switched_off);
    EXPECT_FALSE(session_.strip(1).muted);
    EXPECT_FALSE(session_.strip(0).switched_off);
}

TEST_F(Small_StripControls, AColourPickedInTheMenuIsTheTracks)
{
    opens_colors_ = true;
    screen_.show();
    // The swatches stand in a row from the menu's padding on; the fourth is no track's own here.
    const ImVec2 padding = ImGui::GetStyle().WindowPadding;
    const float side = 1.3f * ImGui::GetFontSize();

    screen_.click(ui::Vec2{100.0f + padding.x + 3.5f * side + 12.0f,
                           224.0f + padding.y + 0.5f * side});

    EXPECT_EQ(session_.timeline().track_color(1), track_palette_color(3));
}
