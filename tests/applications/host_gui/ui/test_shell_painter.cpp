/**************************************************************************/
/* test_shell_painter.cpp                                                 */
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
 * @file test_shell_painter.cpp
 * @brief Checks which parts of a room's shell are drawn.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/room_preset.hpp>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/shell_painter.hpp"

namespace
{
    using SushiDSP::room::RoomScene;

    /// @brief Holds the camera angle that sees the walls with the gate and the door from inside.
    constexpr double K_TO_THE_GATE = 2.34;

    /// @brief Counts the triangles a shell takes, seen from outside over one corner.
    int triangles_of(const RoomScene& shell, bool joints, double azimuth = -0.8)
    {
        int count = 0;
        const TestSupport::InMemoryScreen screen(
            [&](const ui::Canvas& canvas)
            {
                ui::SceneCamera camera;
                camera.set_viewport({0.0f, 0.0f}, {800.0f, 600.0f});
                camera.set_angles(azimuth, 0.6);
                camera.look_at({0.5 * shell.dimensions.x, 0.5 * shell.dimensions.y, 1.0}, 20.0);
                const int before = canvas.draw()->IdxBuffer.Size;
                {
                    ui::ScenePainter painter(canvas.draw(), camera);
                    ui::paint_shell(painter, shell, joints);
                }
                count = (canvas.draw()->IdxBuffer.Size - before) / 3;
            });
        return count;
    }

    /// @brief Returns the shipped garage.
    RoomScene garage()
    {
        return SushiDSP::room::room_preset(SushiDSP::room::RoomKind::Garage).scene();
    }
} // namespace

TEST(Small_ShellPainter, TheJointsOfTheMaterialsAreDrawnOnlyWhenAsked)
{
    EXPECT_GT(triangles_of(garage(), true), triangles_of(garage(), false));
}

TEST(Small_ShellPainter, AnOpeningIsDrawnOnTheWallItIsIn)
{
    RoomScene bare = garage();
    bare.patch_count = 0;

    EXPECT_GT(triangles_of(garage(), false, K_TO_THE_GATE),
              triangles_of(bare, false, K_TO_THE_GATE));
}
