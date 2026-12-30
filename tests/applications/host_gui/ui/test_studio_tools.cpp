/**************************************************************************/
/* test_studio_tools.cpp                                                  */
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
 * @file test_studio_tools.cpp
 * @brief Checks what the buttons over the rooms put in and take away.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/furniture.hpp>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/studio_edits.hpp"
#include "ui/studio_tools.hpp"

namespace
{
    constexpr float K_WIDTH = 830.0f;
    constexpr ui::Vec2 K_FURNITURE{K_WIDTH - 157.0f, 28.0f};

    /// @brief Points at the button that saves the room, beside the room's name.
    constexpr ui::Vec2 K_SAVE{194.0f, 28.0f};

    /// @brief Holds the buttons over the starter rig's room.
    class Small_StudioTools : public TestSupport::EditedRig
    {
        protected:
            ui::StudioStage stage_;
            ui::StudioSelection selection_;
            ui::RoomSaving saving_;
            bool inspector_open_ = true;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    stage_.show({editor_.room(0)}, std::nullopt);
                    ui::draw_studio_tools(canvas, K_WIDTH,
                                          {stage_, selection_, editor_, saved_rooms_, saving_,
                                           inspector_open_});
                }};
    };
} // namespace

TEST_F(Small_StudioTools, TheMicrophoneButtonPutsOneMoreInTheRoom)
{
    const std::size_t before = editor_.room(0).microphones().size();

    screen_.click("+ Mic");

    EXPECT_EQ(editor_.room(0).microphones().size(), before + 1);
}

TEST_F(Small_StudioTools, ARoomChosenInTheListIsMovedInto)
{
    screen_.click(stage_.name_of(0) + "...");

    screen_.click("Bathroom");

    EXPECT_EQ(ui::selected_room_kind(editor_, selection_), SushiDSP::room::RoomKind::Bathroom);
}

TEST_F(Small_StudioTools, TheRoomIsSavedUnderTheNameTyped)
{
    screen_.click(K_SAVE);

    screen_.type("Attic");
    screen_.press(ImGuiKey_Enter);

    EXPECT_TRUE(shelf_files_.exists("rooms/Attic.sdroom"));
}

TEST_F(Small_StudioTools, ARoomWithoutANameIsNotSavedAndTheFieldSaysWhy)
{
    screen_.click(K_SAVE);

    screen_.press(ImGuiKey_Enter);

    EXPECT_TRUE(screen_.shows("Give it a name first."));
}

TEST_F(Small_StudioTools, FurnitureChosenInTheListIsPutInTheRoom)
{
    const std::uint32_t before = editor_.room(0).shell().furnishing_count;
    screen_.click(K_FURNITURE);

    screen_.click(SushiDSP::room::furniture(static_cast<SushiDSP::room::FurnitureId>(0)).name);

    EXPECT_EQ(editor_.room(0).shell().furnishing_count, before + 1);
}

TEST_F(Small_StudioTools, TheInspectorsButtonClosesItsPane)
{
    screen_.click(ui::Vec2{K_WIDTH - 36.0f, 28.0f});

    EXPECT_FALSE(inspector_open_);
}
