/**************************************************************************/
/* test_studio_hand.cpp                                                   */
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
 * @file test_studio_hand.cpp
 * @brief Checks what the pointer takes hold of, moves and lets go of in the rooms.
 * @author Mustafa Garip & Sushi Systems
 */

#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "ui/studio_hand.hpp"

namespace
{
    constexpr ui::Rect K_VIEW{0.0f, 0.0f, 900.0f, 500.0f};

    /// @brief Points at the far corner of the view, where no room stands.
    constexpr ui::Vec2 K_AIR{895.0f, 5.0f};

    /// @brief Holds the starter rig's room on a stage and a hand over it.
    class Small_StudioHand : public TestSupport::EditedRig
    {
        protected:
            Small_StudioHand()
            {
                look();
            }

            /// @brief Puts the room as the editor holds it on the stage.
            void look()
            {
                stage_.show({rooms_.room(0)}, std::nullopt);
                stage_.frame(K_VIEW, K_VIEW);
            }

            /// @brief Returns where the cabinet is seen.
            ui::Vec2 cabinet_on_screen() const
            {
                const SushiDSP::room::Vec3 at = rooms_.room(0).sources().at(0).pose.position;
                return stage_.camera().project({at.x, at.y, at.z}).screen;
            }

            /// @brief Hands one frame of the pointer to the hand.
            void work(ui::Vec2 at, ui::Vec2 moved, bool pressed, bool down)
            {
                ui::StudioPointer pointer;
                pointer.at = at;
                pointer.moved = moved;
                pointer.over = true;
                pointer.pressed = pressed;
                pointer.down = down;
                pointer.reach = 15.0f;
                hand_.work(pointer, {stage_, selection_, rooms_, chain_});
                look();
            }

            /// @brief Returns the listener where it stands.
            ui::SceneItem listener() const
            {
                const SushiDSP::Room::Pose pose = rooms_.room(0).listener();
                return {ui::SceneItemKind::Listener,
                        0,
                        {pose.position.x, pose.position.y, pose.position.z},
                        pose.yaw_rad};
            }

            ui::StudioStage stage_;
            ui::StudioSelection selection_;
            ui::StudioHand hand_;
    };
} // namespace

TEST_F(Small_StudioHand, APressedCabinetIsSelectedInTheRoomAndInTheChain)
{
    chain_.select(std::nullopt);

    work(cabinet_on_screen(), {}, true, true);

    ASSERT_TRUE(selection_.item.has_value());
    EXPECT_EQ(selection_.item->kind, ui::SceneItemKind::Cabinet);
    EXPECT_EQ(chain_.selected(), slot_in(StageKind::Cabinet));
}

TEST_F(Small_StudioHand, AHeldCabinetFollowsThePointer)
{
    const ui::Vec2 start = cabinet_on_screen();
    const SushiDSP::room::Vec3 before = rooms_.room(0).sources()[0].pose.position;
    work(start, {}, true, true);

    work({start.x + 30.0f, start.y}, {30.0f, 0.0f}, false, true);

    const SushiDSP::room::Vec3 after = rooms_.room(0).sources()[0].pose.position;
    EXPECT_NE(after.x, before.x);
    EXPECT_EQ(after.z, before.z);
}

TEST_F(Small_StudioHand, ThePointerOverNothingHoversNothing)
{
    work(K_AIR, {}, false, false);

    EXPECT_FALSE(hand_.hovered().has_value());
}

TEST_F(Small_StudioHand, APressOnNothingLetsTheSelectionGo)
{
    work(cabinet_on_screen(), {}, true, true);
    work(cabinet_on_screen(), {}, false, false);

    work(K_AIR, {}, true, true);

    EXPECT_FALSE(selection_.item.has_value());
}

TEST_F(Small_StudioHand, ARightClickSelectsAndTakesNoHold)
{
    const ui::Vec2 start = cabinet_on_screen();
    const double before = rooms_.room(0).sources()[0].pose.position.x;
    ui::StudioPointer pointer;
    pointer.at = start;
    pointer.over = true;
    pointer.asks = true;
    hand_.work(pointer, {stage_, selection_, rooms_, chain_});
    const bool selected = selection_.item.has_value();

    work({start.x + 30.0f, start.y}, {30.0f, 0.0f}, false, false);

    EXPECT_TRUE(selected);
    EXPECT_EQ(rooms_.room(0).sources()[0].pose.position.x, before);
}

TEST_F(Small_StudioHand, TheArrowOfTheSelectedItemTurnsItTowardThePointer)
{
    const ui::SceneItem before = listener();
    selection_.item = before;
    const ui::Vec2 tip = stage_.camera().project(ui::turning_tip(before)).screen;
    ui::SceneItem turned = before;
    turned.yaw_rad = 1.1;
    const ui::Vec2 wanted = stage_.camera().project(ui::turning_tip(turned)).screen;
    work(tip, {}, true, true);

    work(wanted, {wanted.x - tip.x, wanted.y - tip.y}, false, true);

    // A hundredth of a pixel is far under a thousandth of a radian here.
    EXPECT_NEAR(listener().yaw_rad, 1.1, 1.0e-3);
    EXPECT_DOUBLE_EQ(listener().position.x, before.position.x);
}
