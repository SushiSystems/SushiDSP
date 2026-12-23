/**************************************************************************/
/* test_surface_layout.cpp                                                */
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
 * @file test_surface_layout.cpp
 * @brief Checks how the faces of a room, their patches and their joints are laid out.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/materials.hpp>
#include <SushiDSP/nodes/room/room_preset.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>

#include "ui/surface_layout.hpp"

namespace
{
    using SushiDSP::room::MaterialId;
    using SushiDSP::room::RoomScene;
    using SushiDSP::room::Surface;

    constexpr double K_WIDTH = 5.0;
    constexpr double K_DEPTH = 4.0;
    constexpr double K_HEIGHT = 2.5;

    /// @brief Holds a face with the area a room of the sizes above gives it.
    struct FaceRow
    {
            Surface surface; ///< Holds the face.
            double area_m2;  ///< Holds the product of its two sides.
    };

    class Small_SurfaceFrame : public ::testing::TestWithParam<FaceRow>
    {
    };

    /// @brief Builds an empty room with a curtain and a door on one wall.
    RoomScene wall_with_two_patches()
    {
        RoomScene shell;
        shell.dimensions = {K_WIDTH, K_DEPTH, K_HEIGHT};
        shell.patches[0] = {Surface::MinusY, MaterialId::CurtainHeavyVelour, 4.0};
        shell.patches[1] = {Surface::MinusY, MaterialId::WoodenDoor, 1.9};
        shell.patch_count = 2;
        return shell;
    }
} // namespace

TEST_P(Small_SurfaceFrame, AFacesInwardDirectionLeadsTowardTheRoomsMiddle)
{
    const ui::SurfaceFrame frame =
        ui::surface_frame(GetParam().surface, {K_WIDTH, K_DEPTH, K_HEIGHT});
    const ui::Point3 middle = frame.at(0.5 * frame.width, 0.5 * frame.height);

    const double toward = (0.5 * K_WIDTH - middle.x) * frame.inward.x +
                          (0.5 * K_DEPTH - middle.y) * frame.inward.y +
                          (0.5 * K_HEIGHT - middle.z) * frame.inward.z;
    EXPECT_GT(toward, 0.0);
    EXPECT_DOUBLE_EQ(frame.width * frame.height, GetParam().area_m2);
}

INSTANTIATE_TEST_SUITE_P(Faces, Small_SurfaceFrame,
                         ::testing::Values(FaceRow{Surface::MinusX, 10.0},
                                           FaceRow{Surface::PlusX, 10.0},
                                           FaceRow{Surface::MinusY, 12.5},
                                           FaceRow{Surface::PlusY, 12.5},
                                           FaceRow{Surface::Floor, 20.0},
                                           FaceRow{Surface::Ceiling, 20.0}));

TEST(Small_SurfacePatches, PatchesStandSideBySideInsideTheirWall)
{
    const std::vector<ui::SurfacePatch> patches =
        ui::place_patches(wall_with_two_patches(), Surface::MinusY);

    ASSERT_EQ(patches.size(), 2u);
    EXPECT_GE(patches[0].left, 0.0);
    EXPECT_GE(patches[1].left, patches[0].left + patches[0].width);
    EXPECT_LE(patches[1].left + patches[1].width, K_WIDTH);
}

TEST(Small_SurfacePatches, APatchKeepsItsArea)
{
    const std::vector<ui::SurfacePatch> patches =
        ui::place_patches(wall_with_two_patches(), Surface::MinusY);

    ASSERT_EQ(patches.size(), 2u);
    EXPECT_NEAR(patches[0].width * patches[0].height, 4.0, 1.0e-9);
    EXPECT_NEAR(patches[1].width * patches[1].height, 1.9, 1.0e-9);
}

TEST(Small_SurfacePatches, AFaceWithoutPatchesHasNone)
{
    EXPECT_TRUE(ui::place_patches(wall_with_two_patches(), Surface::PlusX).empty());
}

TEST(Small_SurfaceJoints, AHallsWallHasNoMoreJointsThanAScreenCanShow)
{
    const ui::MaterialLook look{{}, {}, 0.1, 0.1, false};

    // Forty metres at 0.1 m would be 400 joints; each direction stops at fifty.
    EXPECT_LE(ui::joints_of(look, 40.0, 40.0).size(), 100u);
}

TEST(Small_SurfaceJoints, StraightJointsStandAtEveryStepInsideTheFace)
{
    const ui::MaterialLook look{{}, {}, 1.0, 0.0, false};

    EXPECT_EQ(ui::joints_of(look, 4.0, 2.0).size(), 3u);
}
