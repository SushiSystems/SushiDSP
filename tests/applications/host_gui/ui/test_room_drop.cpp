/**************************************************************************/
/* test_room_drop.cpp                                                     */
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
 * @file test_room_drop.cpp
 * @brief Checks where a microphone or a furnishing dropped into the studio lands.
 * @author Mustafa Garip
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "ui/room_drop.hpp"

namespace
{
    using SushiDSP::room::FurnitureId;
    using SushiDSP::room::MicrophoneKind;

    constexpr ui::Rect K_VIEW{0.0f, 0.0f, 900.0f, 500.0f};

    /// @brief Holds the starter rig's room on a stage and nothing selected in it.
    class Small_RoomDrop : public TestSupport::EditedRig
    {
        protected:
            Small_RoomDrop()
            {
                stage_.show({editor_.room(0)}, std::nullopt);
                stage_.frame(K_VIEW, K_VIEW);
            }

            /// @brief Returns where a point of the room is seen.
            ui::Vec2 on_screen(const ui::Point3& at) const
            {
                return stage_.camera().project(at).screen;
            }

            ui::StudioStage stage_;
            ui::StudioSelection selection_;
    };
} // namespace

TEST_F(Small_RoomDrop, AFurnishingLandsOnTheFloorUnderThePointer)
{
    const std::optional<ui::RoomSpot> spot =
        ui::spot_under(stage_, on_screen({1.2, 1.4, 0.0}), FurnitureId::Person);

    ASSERT_TRUE(spot.has_value());
    EXPECT_NEAR(spot->at.x, 1.2, 1.0e-3);
    EXPECT_NEAR(spot->at.y, 1.4, 1.0e-3);
    EXPECT_NEAR(spot->at.z, 0.0, 1.0e-9);
}

TEST_F(Small_RoomDrop, ALoadBesideTheRoomsLandsNowhere)
{
    EXPECT_FALSE(
        ui::spot_under(stage_, {895.0f, 5.0f}, FurnitureId::Person).has_value());
}

TEST_F(Small_RoomDrop, ARoomFullOfFurnitureTakesNoMoreAndStillTakesAMicrophone)
{
    SushiDSP::Room::Arrangement room = editor_.room(0);
    SushiDSP::room::RoomScene shell = room.shell();
    shell.furnishing_count = SushiDSP::room::RoomScene::K_MAX_FURNISHINGS;
    room.set_shell(shell);
    stage_.show({room}, std::nullopt);
    const ui::Vec2 middle =
        on_screen({0.5 * shell.dimensions.x, 0.5 * shell.dimensions.y, 0.0});

    EXPECT_FALSE(ui::spot_under(stage_, middle, FurnitureId::Desk).has_value());
    EXPECT_TRUE(
        ui::spot_under(stage_, middle, MicrophoneKind::Dm421).has_value());
}

TEST_F(Small_RoomDrop, ADroppedFurnishingIsSelectedAndStandsInsideTheWalls)
{
    ui::put_down(editor_, selection_, FurnitureId::BedDouble, {0, {}});

    ASSERT_TRUE(selection_.item.has_value());
    EXPECT_EQ(selection_.item->kind, ui::SceneItemKind::Furnishing);
    const SushiDSP::room::RoomScene shell = editor_.room(0).shell();
    // A bed is 1.6 m by 2 m, and it was let go in the corner.
    EXPECT_NEAR(shell.furnishings[selection_.item->id].x_m, 0.8, 1.0e-6);
    EXPECT_NEAR(shell.furnishings[selection_.item->id].y_m, 1.0, 1.0e-6);
}

TEST_F(Small_RoomDrop, ADroppedMicrophoneIsOfItsKindAndSelected)
{
    ui::put_down(editor_, selection_, MicrophoneKind::Dm421, {0, {1.0, 1.0, 0.6}});

    ASSERT_TRUE(selection_.item.has_value());
    const SushiDSP::Room::Arrangement room = editor_.room(0);
    const SushiDSP::Room::MicrophonePlacement* held = room.find_microphone(selection_.item->id);
    ASSERT_NE(held, nullptr);
    EXPECT_EQ(held->kind, MicrophoneKind::Dm421);
    EXPECT_NEAR(held->pose.position.x, 1.0, 1.0e-6);
}
