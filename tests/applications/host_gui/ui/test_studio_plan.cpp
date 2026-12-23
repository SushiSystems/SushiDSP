/**************************************************************************/
/* test_studio_plan.cpp                                                   */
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
 * @file test_studio_plan.cpp
 * @brief Checks where rooms stand beside each other and what is found under a pointer in them.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_preset.hpp>

#include "ui/scene_camera.hpp"
#include "ui/scene_interaction.hpp"
#include "ui/studio_plan.hpp"

namespace
{
    using SushiDSP::Room::Arrangement;
    using SushiDSP::room::RoomKind;

    constexpr std::uint64_t K_CABINET = 7;
    constexpr std::uint64_t K_MICROPHONE = 9;

    /// @brief Builds a shipped room with a cabinet and a microphone in front of it.
    Arrangement furnished(RoomKind kind)
    {
        const SushiDSP::room::RoomScene scene = SushiDSP::room::room_preset(kind).scene();
        Arrangement room;
        room.set_shell(scene);
        room.set_listener({scene.listener_position, scene.listener_yaw_rad});
        std::string reason;
        SushiDSP::Room::SourcePlacement cabinet;
        cabinet.id = K_CABINET;
        cabinet.pose = {scene.source_position, 0.0};
        room.add_source(cabinet, reason);
        SushiDSP::Room::MicrophonePlacement microphone;
        microphone.id = K_MICROPHONE;
        microphone.pose = {scene.source_position, 0.0};
        microphone.pose.position.x += 1.0;
        room.add_microphone(microphone, reason);
        return room;
    }

    /// @brief Looks along +y at a point from six metres, on a viewport of 800 by 600 pixels.
    ui::SceneCamera looking_at(const ui::Point3& target)
    {
        ui::SceneCamera camera;
        camera.set_viewport({0.0f, 0.0f}, {800.0f, 600.0f});
        camera.set_angles(-1.5707963, 0.3);
        camera.look_at(target, 6.0);
        return camera;
    }

    /// @brief Holds the part of that viewport a framed camera fills: not in its middle.
    constexpr ui::Rect K_FRAME{40.0f, 90.0f, 700.0f, 400.0f};

    /// @brief Plans a garage beside a concert hall.
    ui::StudioPlan two_rooms_on_show()
    {
        return ui::plan_studio({furnished(RoomKind::Garage), furnished(RoomKind::ConcertHall)},
                               std::nullopt);
    }

    /// @brief Lists where the corners of the rooms on show are drawn.
    std::vector<ui::Vec2> corners_on_screen(const ui::StudioPlan& plan,
                                            const ui::SceneCamera::View& view)
    {
        std::vector<ui::Vec2> corners;
        for (const ui::StudioPlan::Place& place : plan.places)
        {
            for (const double x : {0.0, place.size.x})
            {
                for (const double y : {0.0, place.size.y})
                {
                    for (const double z : {0.0, place.size.z})
                    {
                        corners.push_back(
                            view.project({place.origin.x + x, place.origin.y + y, z}).screen);
                    }
                }
            }
        }
        return corners;
    }
} // namespace

TEST(Small_StudioPlan, AFramedCameraShowsEveryCornerInsideTheFrame)
{
    const ui::StudioPlan plan = two_rooms_on_show();
    const ui::SceneCamera::View view = ui::framed(plan, looking_at({}), K_FRAME).view();
    const std::vector<ui::Vec2> corners = corners_on_screen(plan, view);
    EXPECT_TRUE(std::all_of(corners.begin(), corners.end(),
                            [](const ui::Vec2& corner)
                            {
                                // A pixel is the finest a frame can be kept to.
                                return corner.x >= K_FRAME.x - 1.0f &&
                                       corner.x <= K_FRAME.x + K_FRAME.w + 1.0f &&
                                       corner.y >= K_FRAME.y - 1.0f &&
                                       corner.y <= K_FRAME.y + K_FRAME.h + 1.0f;
                            }));
}

TEST(Small_StudioPlan, AFramedCameraFillsTheFrameInOneDirection)
{
    const ui::StudioPlan plan = two_rooms_on_show();
    const ui::SceneCamera::View view = ui::framed(plan, looking_at({}), K_FRAME).view();
    const std::vector<ui::Vec2> corners = corners_on_screen(plan, view);
    const auto [left, right] = std::minmax_element(corners.begin(), corners.end(),
                                                   [](const ui::Vec2& a, const ui::Vec2& b)
                                                   {
                                                       return a.x < b.x;
                                                   });
    const auto [top, bottom] = std::minmax_element(corners.begin(), corners.end(),
                                                   [](const ui::Vec2& a, const ui::Vec2& b)
                                                   {
                                                       return a.y < b.y;
                                                   });
    EXPECT_NEAR(std::max((right->x - left->x) / K_FRAME.w, (bottom->y - top->y) / K_FRAME.h), 1.0f,
                0.01f);
}

TEST(Small_StudioPlan, RoomsStandApartFromLeftToRight)
{
    const ui::StudioPlan plan = ui::plan_studio(
        {furnished(RoomKind::Garage), furnished(RoomKind::Bathroom)}, std::nullopt);

    ASSERT_EQ(plan.places.size(), 2u);
    EXPECT_EQ(plan.places[0].origin.x, 0.0);
    EXPECT_GT(plan.places[1].origin.x, plan.places[0].size.x);
}

TEST(Small_StudioPlan, RoomsStandOnOneMiddleLine)
{
    const ui::StudioPlan plan = ui::plan_studio(
        {furnished(RoomKind::Garage), furnished(RoomKind::Bathroom)}, std::nullopt);

    ASSERT_EQ(plan.places.size(), 2u);
    EXPECT_DOUBLE_EQ(plan.places[0].origin.y + 0.5 * plan.places[0].size.y,
                     plan.places[1].origin.y + 0.5 * plan.places[1].size.y);
}

TEST(Small_StudioPlan, OneRoomOnShowStandsAlone)
{
    const ui::StudioPlan plan =
        ui::plan_studio({furnished(RoomKind::Garage), furnished(RoomKind::Bathroom)}, 1);

    ASSERT_EQ(plan.places.size(), 1u);
    EXPECT_EQ(plan.places[0].room, 1u);
    EXPECT_EQ(plan.places[0].origin.x, 0.0);
}

TEST(Small_StudioPlan, APointOnAFloorFindsItsRoomAndAPointBetweenFindsNone)
{
    const ui::StudioPlan plan = ui::plan_studio(
        {furnished(RoomKind::Garage), furnished(RoomKind::Bathroom)}, std::nullopt);
    const ui::StudioPlan::Place& second = plan.places.at(1);

    EXPECT_EQ(ui::room_at(plan, {1.0, 1.0, 0.0}), 0u);
    EXPECT_EQ(ui::room_at(plan, {second.origin.x + 0.5, second.origin.y + 0.5, 0.0}), 1u);
    EXPECT_FALSE(ui::room_at(plan, {second.origin.x - 0.2, 1.0, 0.0}).has_value());
}

TEST(Small_StudioPlan, AShrunkenRoomIsValidOnceEverythingIsBroughtInside)
{
    Arrangement room = furnished(RoomKind::Garage);
    SushiDSP::room::RoomScene shell = room.shell();
    shell.dimensions = {2.0, 2.2, 2.3};
    shell.patch_count = 0;
    shell.furnishing_count = 0;
    room.set_shell(shell);
    std::string reason;
    ASSERT_FALSE(room.is_valid(reason));

    ui::keep_inside(room);

    EXPECT_TRUE(room.is_valid(reason)) << reason;
    EXPECT_LE(room.listener().position.x, 2.0 - ui::K_SCENE_WALL_MARGIN);
}
