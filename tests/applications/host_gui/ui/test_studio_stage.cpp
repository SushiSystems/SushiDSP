/**************************************************************************/
/* test_studio_stage.cpp                                                  */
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
 * @file test_studio_stage.cpp
 * @brief Checks how the camera follows the rooms on show.
 * @author Mustafa Garip & Sushi Systems
 */

#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/room_preset.hpp>

#include "ui/studio_stage.hpp"

namespace
{
    using SushiDSP::Room::Arrangement;
    using SushiDSP::room::RoomKind;

    constexpr ui::Rect K_VIEW{0.0f, 0.0f, 900.0f, 500.0f};

    /// @brief Returns a shipped room.
    Arrangement shipped(RoomKind kind)
    {
        return Arrangement::from_scene(SushiDSP::room::room_preset(kind).scene());
    }

    /// @brief Holds a stage with a garage on it, seen from where the camera starts.
    class Small_StudioStage : public ::testing::Test
    {
        protected:
            Small_StudioStage()
            {
                stage_.show({shipped(RoomKind::Garage)}, std::nullopt);
                stage_.frame(K_VIEW, K_VIEW);
            }

            ui::StudioStage stage_;
    };
} // namespace

TEST_F(Small_StudioStage, AShippedRoomIsNamedAndAChangedOneIsTheOwners)
{
    Arrangement changed = shipped(RoomKind::Garage);
    SushiDSP::room::RoomScene shell = changed.shell();
    shell.dimensions.x += 0.5;
    changed.set_shell(shell);

    stage_.show({shipped(RoomKind::Garage), changed}, std::nullopt);

    EXPECT_EQ(stage_.name_of(0), "Garage");
    EXPECT_EQ(stage_.name_of(1), "Own room");
}

TEST_F(Small_StudioStage, ARoomThatEqualsASavedOneTakesItsName)
{
    Arrangement attic = shipped(RoomKind::Garage);
    SushiDSP::room::RoomScene shell = attic.shell();
    shell.dimensions.x += 0.5;
    attic.set_shell(shell);

    stage_.show({attic}, std::nullopt, {{"rooms/Attic.sdroom", "Attic", attic}});

    EXPECT_EQ(stage_.name_of(0), "Attic");
}

TEST_F(Small_StudioStage, OneRoomOnShowHidesTheOthers)
{
    stage_.show({shipped(RoomKind::Garage), shipped(RoomKind::Studio)}, 1);

    EXPECT_EQ(stage_.place_of(0), nullptr);
    EXPECT_NE(stage_.place_of(1), nullptr);
}

TEST_F(Small_StudioStage, AFrameOfTheSameRoomLeavesTheCameraWhereItWasPut)
{
    stage_.camera().zoom(0.5);
    const double near = stage_.camera().distance();

    stage_.frame(K_VIEW, K_VIEW);

    EXPECT_DOUBLE_EQ(stage_.camera().distance(), near);
}

TEST_F(Small_StudioStage, AResizedViewKeepsTheZoom)
{
    const double whole = stage_.camera().distance();
    stage_.camera().zoom(0.5);
    const ui::Rect smaller{0.0f, 0.0f, 450.0f, 250.0f};

    stage_.frame(smaller, smaller);

    EXPECT_NEAR(stage_.camera().distance(), 0.5 * whole, 1.0e-3 * whole);
}

TEST_F(Small_StudioStage, TurningBackShowsTheWholeRoomAgain)
{
    const double whole = stage_.camera().distance();
    stage_.camera().zoom(0.5);

    stage_.turn_back();
    stage_.frame(K_VIEW, K_VIEW);

    EXPECT_NEAR(stage_.camera().distance(), whole, 1.0e-6 * whole);
}
