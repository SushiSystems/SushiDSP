/**************************************************************************/
/* test_studio_view.cpp                                                   */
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
 * @file test_studio_view.cpp
 * @brief Checks that the studio follows the chain and opens its panes.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/studio_view.hpp"

namespace
{
    constexpr ui::Vec2 K_VIEW{1130.0f, 490.0f};

    /// @brief Points at the button that opens and closes the pane beside the rooms.
    constexpr ui::Vec2 K_INSPECTOR{K_VIEW.x - 300.0f - 36.0f, 28.0f};

    /// @brief Holds the studio with the starter rig's cabinet selected.
    class Small_StudioView : public TestSupport::EditedRig
    {
        protected:
            Small_StudioView()
            {
                editor_.select(slot_in(StageKind::Cabinet));
                screen_.show();
            }

            ui::StudioView view_{"no such folder"};
            ui::Page page_ = ui::Page::Gear;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    view_.draw(canvas, K_VIEW, {editor_, editor_, rig_, rig_, shelf_}, page_);
                }};
    };
} // namespace

TEST_F(Small_StudioView, TheChainsCabinetIsTheItemWorkedOn)
{
    ASSERT_TRUE(view_.selection().item.has_value());
    EXPECT_EQ(view_.selection().item->kind, ui::SceneItemKind::Cabinet);
    EXPECT_EQ(view_.selection().item->id, slot_in(StageKind::Cabinet));
}

TEST_F(Small_StudioView, ThePaneBesideTheRoomsIsClosedByItsButton)
{
    const bool open = screen_.shows("Ceiling");

    screen_.click(K_INSPECTOR);

    EXPECT_TRUE(open);
    EXPECT_FALSE(screen_.shows("Ceiling"));
}

TEST_F(Small_StudioView, TheResponsesTakeThePlaceOfTheRoomAndGiveItBack)
{
    screen_.click("Responses");
    const bool turned = screen_.shows("The whole cabinet");
    const bool room_hidden = !screen_.shows("Ceiling");

    screen_.click("Room");

    EXPECT_TRUE(turned);
    EXPECT_TRUE(room_hidden);
    EXPECT_FALSE(screen_.shows("The whole cabinet"));
}

TEST_F(Small_StudioView, ADroppedFileIsForTheTracksWhileTheRoomIsOnShow)
{
    EXPECT_EQ(view_.take_file({editor_, editor_, rig_, rig_, shelf_}, "none.wav"), std::nullopt);
}

TEST_F(Small_StudioView, ADroppedFileIsForTheCabinetWhileItsResponsesAreOnShow)
{
    screen_.click("Responses");

    const std::optional<std::string> answer =
        view_.take_file({editor_, editor_, rig_, rig_, shelf_}, "none.wav");

    ASSERT_TRUE(answer.has_value());
    EXPECT_NE(*answer, "");
}

TEST_F(Small_StudioView, AnotherRigStartsWithNothingSelected)
{
    view_.reset();

    EXPECT_FALSE(view_.selection().item.has_value());
}
