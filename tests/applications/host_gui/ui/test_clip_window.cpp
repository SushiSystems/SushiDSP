/**************************************************************************/
/* test_clip_window.cpp                                                   */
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
 * @file test_clip_window.cpp
 * @brief Tests the window with the level and the fades of the selected clips.
 * @author Mustafa Garip
 */

#include <cstdint>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "applications/host_gui/ui/tracks_page.hpp"
#include "ui/clip_window.hpp"

namespace
{
    /// @brief Holds the window over a session with one clip of 9600 frames.
    class Small_ClipWindow : public TestSupport::TracksPage
    {
        protected:
            Small_ClipWindow() : clip_(place(0, "riff", 0, 9600))
            {
            }

            /// @brief Selects the clip and shows what the window makes of it.
            void select()
            {
                editor_.select({clip_});
                screen_.show();
            }

            std::uint64_t clip_;
            bool is_open_ = true;
            ui::LaneEditor editor_;
            ui::ClipWindow window_;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    window_.draw(canvas, {200.0f, 100.0f},
                                                                 session_.timeline(), editor_,
                                                                 48000.0, is_open_);
                                                }};
    };
} // namespace

TEST_F(Small_ClipWindow, WithoutASelectionItSaysWhatToDo)
{
    EXPECT_TRUE(screen_.shows("Click a clip for its level"));
}

TEST_F(Small_ClipWindow, TheLevelIsDraggedInOneStepOfUndo)
{
    select();
    const ui::Vec2 name = screen_.place_of("Level");
    // The slider runs from -36 to 12 dB, so 0 dB stands at three quarters of its 208 units.
    const ui::Vec2 cap{214.0f + 0.75f * 208.0f, name.y + 19.0f};

    screen_.drag(cap, {cap.x - 46.0f, cap.y});
    const float dragged = clips_on(0).at(0).level_db;
    session_.timeline().undo();

    EXPECT_LT(dragged, -6.0f);
    EXPECT_EQ(clips_on(0).at(0).level_db, 0.0f);
}

TEST_F(Small_ClipWindow, AFadeIsTypedInMilliseconds)
{
    select();
    const ui::Vec2 name = screen_.place_of("Fade in");

    // The right button on the slider under the name opens the field.
    screen_.click(ui::Vec2{300.0f, name.y + 19.0f}, ImGuiMouseButton_Right);
    screen_.type("100");
    screen_.press(ImGuiKey_Enter);

    EXPECT_EQ(clips_on(0).at(0).fade_in_frames, 4800u);
    EXPECT_EQ(clips_on(0).at(0).fade_out_frames, 0u);
}
