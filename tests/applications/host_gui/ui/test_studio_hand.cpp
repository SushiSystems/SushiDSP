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
                stage_.show({editor_.room(0)}, std::nullopt);
                stage_.frame(K_VIEW, K_VIEW);
            }

            /// @brief Returns where the cabinet is seen.
            ui::Vec2 cabinet_on_screen() const
            {
                const SushiDSP::room::Vec3 at = editor_.room(0).sources().at(0).pose.position;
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
                pointer.pulls = down;
                pointer.reach = 15.0f;
                hand_.work(pointer, {stage_, selection_, editor_, editor_});
                look();
            }

            ui::StudioStage stage_;
            ui::StudioSelection selection_;
            ui::StudioHand hand_;
    };
} // namespace

TEST_F(Small_StudioHand, APressedCabinetIsSelectedInTheRoomAndInTheChain)
{
    editor_.select(std::nullopt);

    work(cabinet_on_screen(), {}, true, true);

    ASSERT_TRUE(selection_.item.has_value());
    EXPECT_EQ(selection_.item->kind, ui::SceneItemKind::Cabinet);
    EXPECT_EQ(editor_.selected(), slot_in(StageKind::Cabinet));
}

TEST_F(Small_StudioHand, AHeldCabinetFollowsThePointer)
{
    const ui::Vec2 start = cabinet_on_screen();
    const SushiDSP::room::Vec3 before = editor_.room(0).sources()[0].pose.position;
    work(start, {}, true, true);

    work({start.x + 30.0f, start.y}, {30.0f, 0.0f}, false, true);

    const SushiDSP::room::Vec3 after = editor_.room(0).sources()[0].pose.position;
    EXPECT_NE(after.x, before.x);
    EXPECT_EQ(after.z, before.z);
}

TEST_F(Small_StudioHand, ThePointerOverNothingHoversNothing)
{
    work(K_AIR, {}, false, false);

    EXPECT_FALSE(hand_.hovered().has_value());
}

TEST_F(Small_StudioHand, ADragThatStartsOnNothingTurnsTheCamera)
{
    const double before = stage_.camera().view().eye().x;
    work(K_AIR, {}, true, true);

    work({K_AIR.x - 40.0f, K_AIR.y}, {-40.0f, 0.0f}, false, true);

    EXPECT_NE(stage_.camera().view().eye().x, before);
}

TEST_F(Small_StudioHand, TheWheelTurnedAwayBringsTheCameraNearer)
{
    const double before = stage_.camera().distance();
    ui::StudioPointer pointer;
    pointer.at = K_AIR;
    pointer.over = true;
    pointer.wheel = 1.0f;

    hand_.work(pointer, {stage_, selection_, editor_, editor_});

    EXPECT_NEAR(stage_.camera().distance(), 0.9 * before, 1.0e-9 * before);
}
