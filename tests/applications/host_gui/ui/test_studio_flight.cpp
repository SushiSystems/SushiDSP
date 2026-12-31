/**************************************************************************/
/* test_studio_flight.cpp                                                 */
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
 * @file test_studio_flight.cpp
 * @brief Tests how the pointer and the keys move the camera of the rooms.
 * @author Mustafa Garip
 */

#include <cmath>

#include <gtest/gtest.h>

#include "ui/studio_flight.hpp"

namespace
{
    /// @brief Bounds the rounding of a place in metres and of a point in pixels.
    constexpr double K_ROUNDING_M = 1.0e-9;
    constexpr double K_ROUNDING_PX = 1.0e-3;

    /// @brief Returns a camera that looks at a point one metre up from eight metres.
    ui::SceneCamera camera()
    {
        ui::SceneCamera made;
        made.set_viewport({0.0f, 0.0f}, {800.0f, 600.0f});
        made.set_angles(-0.9, 0.5);
        made.look_at({3.0, 2.0, 1.0}, 8.0);
        return made;
    }

    /// @brief Returns the way between two points.
    double way(const ui::Point3& from, const ui::Point3& to)
    {
        return std::hypot(to.x - from.x, to.y - from.y, to.z - from.z);
    }

    /// @brief Returns a frame with one key held.
    ui::StudioFlight key(const ui::Point3& held, bool is_fast = false)
    {
        ui::StudioFlight flight;
        flight.keys = held;
        flight.is_fast = is_fast;
        flight.seconds = 0.05f;
        return flight;
    }

    /// @brief Returns a frame of a drag.
    ui::StudioFlight drag(ui::CameraDrag kind, ui::Vec2 moved)
    {
        ui::StudioFlight flight;
        flight.drag = kind;
        flight.moved = moved;
        return flight;
    }
} // namespace

TEST(Small_StudioFlight, LookingRoundLeavesTheCameraWhereItStands)
{
    ui::SceneCamera moved = camera();

    ui::fly(moved, drag(ui::CameraDrag::Look, {90.0f, -300.0f}));

    EXPECT_NEAR(way(camera().view().eye(), moved.view().eye()), 0.0, K_ROUNDING_M);
    EXPECT_GT(way(camera().target(), moved.target()), 1.0);
}

TEST(Small_StudioFlight, ALookToTheRightMovesTheRoomToTheLeft)
{
    ui::SceneCamera moved = camera();

    ui::fly(moved, drag(ui::CameraDrag::Look, {40.0f, 0.0f}));

    EXPECT_LT(moved.project(camera().target()).screen.x, 400.0f);
}

TEST(Small_StudioFlight, AnOrbitKeepsTheTargetInTheMiddle)
{
    ui::SceneCamera moved = camera();

    ui::fly(moved, drag(ui::CameraDrag::Orbit, {60.0f, 20.0f}));

    EXPECT_NEAR(way(camera().target(), moved.target()), 0.0, K_ROUNDING_M);
    EXPECT_GT(way(camera().view().eye(), moved.view().eye()), 0.5);
}

TEST(Small_StudioFlight, APannedPointFollowsThePointer)
{
    ui::SceneCamera moved = camera();

    ui::fly(moved, drag(ui::CameraDrag::Pan, {50.0f, -30.0f}));

    const ui::Vec2 seen = moved.project(camera().target()).screen;
    EXPECT_NEAR(seen.x, 450.0, K_ROUNDING_PX);
    EXPECT_NEAR(seen.y, 270.0, K_ROUNDING_PX);
}

TEST(Small_StudioFlight, TheWheelTurnedAwayBringsTheCameraNearer)
{
    ui::SceneCamera moved = camera();
    ui::StudioFlight flight;
    flight.wheel = 1.0f;

    ui::fly(moved, flight);

    EXPECT_NEAR(moved.distance(), 7.2, K_ROUNDING_M);
}

TEST(Small_StudioFlight, TheKeyAheadFliesStraightIntoTheView)
{
    ui::SceneCamera moved = camera();

    ui::fly(moved, key({0.0, 1.0, 0.0}));

    const ui::SceneCamera::Projection ahead = moved.project(camera().target());
    EXPECT_NEAR(ahead.screen.x, 400.0, K_ROUNDING_PX);
    EXPECT_NEAR(ahead.screen.y, 300.0, K_ROUNDING_PX);
    EXPECT_LT(ahead.depth, 8.0);
}

TEST(Small_StudioFlight, TheKeyToTheRightMovesTheRoomToTheLeft)
{
    ui::SceneCamera moved = camera();

    ui::fly(moved, key({1.0, 0.0, 0.0}));

    EXPECT_LT(moved.project(camera().target()).screen.x, 400.0f);
    EXPECT_NEAR(moved.view().eye().z, camera().view().eye().z, K_ROUNDING_M);
}

TEST(Small_StudioFlight, TheKeyUpwardLiftsTheCameraAlone)
{
    ui::SceneCamera moved = camera();

    ui::fly(moved, key({0.0, 0.0, 1.0}));

    EXPECT_GT(moved.view().eye().z, camera().view().eye().z);
    EXPECT_NEAR(moved.view().eye().x, camera().view().eye().x, K_ROUNDING_M);
}

TEST(Small_StudioFlight, AFastFlightGoesThreeTimesAsFar)
{
    ui::SceneCamera slow = camera();
    ui::SceneCamera fast = camera();

    ui::fly(slow, key({0.0, 0.0, 1.0}));
    ui::fly(fast, key({0.0, 0.0, 1.0}, true));

    const double start = camera().view().eye().z;
    EXPECT_NEAR(fast.view().eye().z - start, 3.0 * (slow.view().eye().z - start), K_ROUNDING_M);
}

TEST(Small_StudioFlight, TheCameraStaysAboveTheFloor)
{
    ui::SceneCamera moved = camera();
    moved.look_at({3.0, 2.0, -20.0}, 8.0);

    ui::fly(moved, key({0.0, 0.0, -1.0}));

    EXPECT_GT(moved.view().eye().z, 0.0);
}

TEST(Small_StudioFlight, ACameraThatLooksUpSeesTheHorizonUnderItsMiddle)
{
    ui::SceneCamera moved = camera();

    ui::fly(moved, drag(ui::CameraDrag::Look, {0.0f, -300.0f}));

    ui::Point3 floor;
    EXPECT_FALSE(moved.unproject_onto_plane({400.0f, 300.0f}, 0.0, floor));
}
