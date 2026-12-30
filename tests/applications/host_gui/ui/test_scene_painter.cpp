/**************************************************************************/
/* test_scene_painter.cpp                                                 */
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
 * @file test_scene_painter.cpp
 * @brief Checks what of a scene is drawn from where the camera stands.
 * @author Mustafa Garip & Sushi Systems
 */

#include <functional>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/scene_painter.hpp"

namespace
{
    using ui::Point3;

    constexpr ui::Color K_WHITE = ui::rgba(255, 255, 255);

    /// @brief Looks at the origin from four metres, from beside and above, so that three faces of
    /// a box there turn to the eye.
    ui::SceneCamera corner_camera()
    {
        ui::SceneCamera camera;
        camera.set_viewport({0.0f, 0.0f}, {800.0f, 600.0f});
        camera.set_angles(-0.8, 0.6);
        camera.look_at({0.0, 0.0, 0.0}, 4.0);
        return camera;
    }

    /// @brief Counts the triangles a painter draws.
    int triangles_of(const std::function<void(ui::ScenePainter&)>& paint)
    {
        int count = 0;
        const TestSupport::InMemoryScreen screen(
            [&](const ui::Canvas& canvas)
            {
                const int before = canvas.draw()->IdxBuffer.Size;
                {
                    ui::ScenePainter painter(canvas.draw(), corner_camera());
                    paint(painter);
                }
                count = (canvas.draw()->IdxBuffer.Size - before) / 3;
            });
        return count;
    }

    /// @brief Returns a square of one metre on the floor.
    std::vector<Point3> floor_square()
    {
        return {{-0.5, -0.5, 0.0}, {0.5, -0.5, 0.0}, {0.5, 0.5, 0.0}, {-0.5, 0.5, 0.0}};
    }
} // namespace

TEST(Small_ScenePainter, AShapeInFrontOfTheEyeIsNotCut)
{
    EXPECT_EQ(ui::cut_to_view(corner_camera().view(), floor_square()).size(), 4u);
}

TEST(Small_ScenePainter, AShapeBehindTheEyeIsCutAway)
{
    const ui::SceneCamera::View view = corner_camera().view();
    const Point3 eye = view.eye();
    const auto behind = [&eye](double aside)
    {
        return Point3{2.0 * eye.x + aside, 2.0 * eye.y, 2.0 * eye.z};
    };

    EXPECT_TRUE(ui::cut_to_view(view, {behind(0.0), behind(0.1), behind(0.2)}).empty());
}

TEST(Small_ScenePainter, AShapeThatReachesBehindTheEyeIsCutBeforeIt)
{
    const ui::SceneCamera::View view = corner_camera().view();
    const Point3 eye = view.eye();

    const std::vector<Point3> kept =
        ui::cut_to_view(view, {{0.0, 0.0, 0.0}, {2.0 * eye.x, 2.0 * eye.y, 2.0 * eye.z}});

    ASSERT_FALSE(kept.empty());
    for (const Point3& corner : kept)
    {
        EXPECT_GT(view.depth_of(corner), ui::SceneCamera::K_NEAR_PLANE);
    }
}

TEST(Small_ScenePainter, ABoxShowsTheThreeFacesTurnedToTheEye)
{
    const int count = triangles_of(
        [](ui::ScenePainter& painter)
        {
            painter.draw(ui::BoxPiece{ui::oriented_box({0.0, 0.0, 0.0}, 0.0, 1.0, 1.0, 1.0), K_WHITE});
        });

    EXPECT_EQ(count, 3 * 2);
}

TEST(Small_ScenePainter, ADecalIsSeenFromItsFrontAlone)
{
    const auto facing = [](double up)
    {
        return triangles_of(
            [up](ui::ScenePainter& painter)
            {
                painter.draw(ui::DecalPiece{floor_square(), {0.0, 0.0, up}, K_WHITE});
            });
    };

    EXPECT_EQ(facing(1.0), 2);
    EXPECT_EQ(facing(-1.0), 0);
}

TEST(Small_ScenePainter, TheNearerOfTwoObjectsIsDrawnLast)
{
    ui::SceneObject near;
    near.anchor = corner_camera().view().eye();
    ui::SceneObject far;
    far.anchor = {0.0, 0.0, 0.0};
    std::vector<ui::SceneObject> objects = {near, far};

    triangles_of(
        [&objects](ui::ScenePainter& painter)
        {
            painter.objects(objects);
        });

    EXPECT_EQ(objects.front().anchor.x, 0.0);
    EXPECT_EQ(objects.back().anchor.x, near.anchor.x);
}

TEST(Small_ScenePainter, TheDrawListsFlagsAreGivenBack)
{
    ImDrawListFlags before = 0;
    ImDrawListFlags after = 0;
    const TestSupport::InMemoryScreen screen(
        [&](const ui::Canvas& canvas)
        {
            before = canvas.draw()->Flags;
            {
                const ui::ScenePainter painter(canvas.draw(), corner_camera());
            }
            after = canvas.draw()->Flags;
        });

    EXPECT_EQ(after, before);
}
