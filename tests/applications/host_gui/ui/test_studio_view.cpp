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

#include <cstdint>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/room_drag.hpp"
#include "ui/studio_view.hpp"
#include "ui/widgets.hpp"

namespace
{
    constexpr ui::Vec2 K_VIEW{1130.0f, 490.0f};

    /// @brief Points at the button that opens and closes the pane beside the rooms.
    constexpr ui::Vec2 K_INSPECTOR{K_VIEW.x - 300.0f - 36.0f, 28.0f};

    /// @brief Points at the first of the three faces of a cabinet.
    constexpr ui::Vec2 K_CABINET_FACE{53.0f, 28.0f};

    /// @brief Points at a corner of the rooms where nothing stands.
    constexpr ui::Vec2 K_AIR{12.0f, 90.0f};

    /// @brief Points under the view.
    constexpr ui::Vec2 K_OUTSIDE{600.0f, 800.0f};

    /// @brief Holds an entry under the view that offers a chair.
    constexpr ui::Rect K_OFFER{100.0f, 700.0f, 80.0f, 80.0f};

    /// @brief Holds the studio turned to the room of the starter rig's cabinet, which is selected.
    class Small_StudioView : public TestSupport::EditedRig
    {
        protected:
            Small_StudioView()
            {
                chain_.select(slot_in(StageKind::Cabinet));
                screen_.show();
                screen_.click("Room");
            }

            /// @brief Returns a number that changes when anything on the screen moves.
            static double picture()
            {
                double sum = 0.0;
                for (const ImDrawList* list : ImGui::GetDrawData()->CmdLists)
                {
                    for (const ImDrawVert& corner : list->VtxBuffer)
                    {
                        sum += static_cast<double>(corner.pos.x) +
                               3.0 * static_cast<double>(corner.pos.y);
                    }
                }
                return sum;
            }

            /// @brief Holds the key that flies ahead for a tenth of a second at a point.
            void fly_ahead(ui::Vec2 at)
            {
                screen_.point(at);
                screen_.hold(ImGuiKey_W);
                screen_.wait(0.1f);
                screen_.release(ImGuiKey_W);
                screen_.point(K_OUTSIDE);
                screen_.show();
            }

            ui::StudioView view_{"no such folder"};
            ui::Page page_ = ui::Page::Gear;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    view_.draw(canvas, K_VIEW, {chain_, rooms_, rig_, rig_, shelf_, saved_rooms_},
                               page_);
                    ui::press_area(canvas, "offer", K_OFFER);
                    ui::offer_furniture(canvas, SushiDSP::room::FurnitureId::ChairUpholstered);
                }};
    };
} // namespace

TEST_F(Small_StudioView, TheChainsCabinetIsTheItemWorkedOn)
{
    ASSERT_TRUE(view_.selection().item.has_value());
    EXPECT_EQ(view_.selection().item->kind, ui::SceneItemKind::Cabinet);
    EXPECT_EQ(view_.selection().item->id, slot_in(StageKind::Cabinet));
}

TEST_F(Small_StudioView, ACabinetOpensOnItsBox)
{
    view_.leave();
    screen_.show();

    EXPECT_TRUE(screen_.shows("Open back"));
}

TEST_F(Small_StudioView, AFurnishingLetGoOverTheRoomStandsInItAndIsSelected)
{
    const std::uint32_t before = rooms_.room(0).shell().furnishing_count;

    screen_.drag(K_OFFER.centre(), {0.5f * (K_VIEW.x - 300.0f), 0.55f * K_VIEW.y});

    EXPECT_EQ(rooms_.room(0).shell().furnishing_count, before + 1u);
    ASSERT_TRUE(view_.selection().item.has_value());
    EXPECT_EQ(view_.selection().item->kind, ui::SceneItemKind::Furnishing);
}

TEST_F(Small_StudioView, AFurnishingTakenUpTurnsFromTheResponsesToTheRoom)
{
    screen_.click("Responses");

    screen_.drag(K_OFFER.centre(), {K_OFFER.x + 200.0f, K_OFFER.y});

    EXPECT_FALSE(screen_.shows("The whole cabinet"));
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
    EXPECT_EQ(view_.take_file({chain_, rooms_, rig_, rig_, shelf_, saved_rooms_}, "none.wav"),
              std::nullopt);
}

TEST_F(Small_StudioView, ADroppedFileIsForTheCabinetWhileItsResponsesAreOnShow)
{
    screen_.click("Responses");

    const std::optional<std::string> answer =
        view_.take_file({chain_, rooms_, rig_, rig_, shelf_, saved_rooms_}, "none.wav");

    ASSERT_TRUE(answer.has_value());
    EXPECT_NE(*answer, "");
}

TEST_F(Small_StudioView, AnotherRigStartsWithNothingSelected)
{
    view_.reset();

    EXPECT_FALSE(view_.selection().item.has_value());
}

TEST_F(Small_StudioView, TheBoxOfTheCabinetHasItsOwnFace)
{
    screen_.click(K_CABINET_FACE);

    EXPECT_TRUE(screen_.shows("Open back"));
    EXPECT_FALSE(screen_.shows("The whole cabinet"));
}

TEST_F(Small_StudioView, ARightClickOpensTheSettingsOfWhatIsThere)
{
    screen_.click(K_INSPECTOR);
    const bool closed = !screen_.shows("Ceiling");

    screen_.click(K_AIR, ImGuiMouseButton_Right);

    EXPECT_TRUE(closed);
    EXPECT_TRUE(screen_.shows("Ceiling"));
    EXPECT_FALSE(view_.selection().item.has_value());
}

TEST_F(Small_StudioView, ADragWithTheRightButtonOpensNoSettings)
{
    screen_.click(K_INSPECTOR);

    screen_.drag(K_AIR, {K_AIR.x + 60.0f, K_AIR.y}, ImGuiMouseButton_Right);

    EXPECT_FALSE(screen_.shows("Ceiling"));
}

TEST_F(Small_StudioView, AKeyFliesWhileThePointerIsOverTheRooms)
{
    screen_.point(K_OUTSIDE);
    screen_.show();
    const double before = picture();

    fly_ahead(K_AIR);

    EXPECT_NE(picture(), before);
}

TEST_F(Small_StudioView, AKeyPressedElsewhereLeavesTheCamera)
{
    screen_.point(K_OUTSIDE);
    screen_.show();
    const double before = picture();

    fly_ahead(K_OUTSIDE);

    EXPECT_EQ(picture(), before);
}
