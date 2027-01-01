/**************************************************************************/
/* test_room_model.cpp                                                    */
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
 * @file test_room_model.cpp
 * @brief Checks where the furnishings without a place are drawn and what a room lists.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/furniture.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_preset.hpp>

#include "ui/room_model.hpp"
#include "ui/scene_interaction.hpp"

namespace
{
    using SushiDSP::room::RoomKind;

    /// @brief Holds a bound no shipped room reaches.
    constexpr std::size_t K_NO_BOUND = 2000;

    /// @brief Builds a shipped room with one cabinet at the room's own place.
    SushiDSP::Room::Arrangement room_with_a_cabinet(RoomKind kind)
    {
        const SushiDSP::room::RoomScene shell = SushiDSP::room::room_preset(kind).scene();
        SushiDSP::Room::Arrangement arrangement;
        arrangement.set_shell(shell);
        std::string reason;
        arrangement.add_source({1, {shell.source_position, shell.source_yaw_rad}}, reason);
        return arrangement;
    }

    /// @brief Builds a bedroom-sized room with unplaced furnishings and three cabinets side by side.
    SushiDSP::Room::Arrangement unplaced_room_with_three_cabinets()
    {
        SushiDSP::room::RoomScene shell = SushiDSP::room::room_preset(RoomKind::LivingRoom).scene();
        shell.furnishings[0] = {SushiDSP::room::FurnitureId::BedDouble, 1.0};
        shell.furnishings[1] = {SushiDSP::room::FurnitureId::Desk, 1.0};
        shell.furnishings[2] = {SushiDSP::room::FurnitureId::WardrobeModule, 3.0};
        shell.furnishings[3] = {SushiDSP::room::FurnitureId::ChairUpholstered, 1.0};
        shell.furnishing_count = 4;
        SushiDSP::Room::Arrangement arrangement;
        arrangement.set_shell(shell);
        std::string reason;
        SushiDSP::Room::Pose pose{shell.source_position, shell.source_yaw_rad};
        arrangement.add_source({1, pose}, reason);
        pose.position.y -= 1.0;
        arrangement.add_source({2, pose}, reason);
        pose.position.y += 2.0;
        arrangement.add_source({3, pose}, reason);
        return arrangement;
    }

    /// @brief Reports whether two spread things cover the same floor. Every wall is square to the
    /// others, so a box lies along x or along y.
    bool overlap(const ui::SpreadItem& left, const ui::SpreadItem& right)
    {
        const auto side = [](const ui::SpreadItem& item, bool along_x)
        {
            const auto& box = SushiDSP::room::furniture(item.item).box_m;
            const bool turned = std::fabs(std::sin(item.place.yaw_rad)) > 0.5;
            return static_cast<double>(turned == along_x ? box[1] : box[0]);
        };
        return std::fabs(left.place.x_m - right.place.x_m) <
                   0.5 * (side(left, true) + side(right, true)) - 1.0e-6 &&
               std::fabs(left.place.y_m - right.place.y_m) <
                   0.5 * (side(left, false) + side(right, false)) - 1.0e-6;
    }

    /// @brief Returns the distance on the floor between a spread thing and the first cabinet.
    double distance_to_cabinet(const ui::SpreadItem& item,
                               const SushiDSP::Room::Arrangement& arrangement)
    {
        const auto& cabinet = arrangement.sources().front().pose.position;
        return std::hypot(item.place.x_m - cabinet.x, item.place.y_m - cabinet.y);
    }
} // namespace

TEST(Small_RoomModel, ARoomWhoseFurnitureIsAllPlacedSpreadsNothing)
{
    EXPECT_TRUE(ui::spread_out(room_with_a_cabinet(RoomKind::Garage), K_NO_BOUND).empty());
}

TEST(Small_RoomModel, SpreadThingsStandInsideTheRoom)
{
    const SushiDSP::Room::Arrangement club = room_with_a_cabinet(RoomKind::Club);
    const std::vector<ui::SpreadItem> spread = ui::spread_out(club, K_NO_BOUND);
    const SushiDSP::room::Vec3 size = club.shell().dimensions;
    ASSERT_FALSE(spread.empty());
    EXPECT_TRUE(std::all_of(spread.begin(), spread.end(),
                            [&size](const ui::SpreadItem& item)
                            {
                                return item.place.x_m > 0.0 && item.place.x_m < size.x &&
                                       item.place.y_m > 0.0 && item.place.y_m < size.y;
                            }));
}

TEST(Small_RoomModel, NothingIsSpreadOntoTheCabinet)
{
    const SushiDSP::Room::Arrangement club = room_with_a_cabinet(RoomKind::Club);
    const std::vector<ui::SpreadItem> spread = ui::spread_out(club, K_NO_BOUND);
    ASSERT_FALSE(spread.empty());
    // A person's box is under half a metre wide, so 0.9 m keeps clear of a cabinet.
    EXPECT_TRUE(std::all_of(spread.begin(), spread.end(),
                            [&club](const ui::SpreadItem& item)
                            {
                                return distance_to_cabinet(item, club) >= 0.9;
                            }));
}

TEST(Small_RoomModel, EveryFurnishingOfTheLivingRoomIsSelectableAndMovable)
{
    const SushiDSP::Room::Arrangement living = room_with_a_cabinet(RoomKind::LivingRoom);
    const std::vector<ui::SceneItem> items = ui::scene_items(living);
    const std::size_t movable = static_cast<std::size_t>(std::count_if(
        items.begin(), items.end(),
        [](const ui::SceneItem& item) { return item.kind == ui::SceneItemKind::Furnishing; }));

    EXPECT_EQ(movable, 6u);
    EXPECT_TRUE(ui::spread_out(living, K_NO_BOUND).empty());
}

TEST(Small_RoomModel, EveryUnplacedFurnishingFindsAPlaceBesideThreeCabinets)
{
    // A bed, a desk, three wardrobe modules and a chair.
    EXPECT_EQ(ui::spread_out(unplaced_room_with_three_cabinets(), K_NO_BOUND).size(), 6u);
}

TEST(Small_RoomModel, FurnitureAlongTheWallsSharesNoFloor)
{
    const std::vector<ui::SpreadItem> spread =
        ui::spread_out(unplaced_room_with_three_cabinets(), K_NO_BOUND);
    ASSERT_FALSE(spread.empty());
    EXPECT_TRUE(std::all_of(spread.begin(), spread.end(),
                            [&spread](const ui::SpreadItem& item)
                            {
                                return std::count_if(spread.begin(), spread.end(),
                                                     [&item](const ui::SpreadItem& other)
                                                     {
                                                         return overlap(item, other);
                                                     }) == 1;
                            }));
}

TEST(Small_RoomModel, AnAudienceWithChairsSits)
{
    const std::vector<ui::SpreadItem> spread =
        ui::spread_out(room_with_a_cabinet(RoomKind::ConcertHall), K_NO_BOUND);
    ASSERT_FALSE(spread.empty());
    EXPECT_TRUE(spread.front().seated);
}

TEST(Small_RoomModel, TheBoundLimitsHowManyThingsAreSpread)
{
    EXPECT_EQ(ui::spread_out(room_with_a_cabinet(RoomKind::ConcertHall), 40).size(), 40u);
}

TEST(Small_RoomModel, ARoomListsItsGearItsListenerAndItsPlacedFurniture)
{
    const SushiDSP::Room::Arrangement garage = room_with_a_cabinet(RoomKind::Garage);
    // One cabinet, one listener and the garage's three furnishings.
    EXPECT_EQ(ui::room_objects(garage, {}, K_NO_BOUND).size(),
              2u + garage.shell().furnishing_count);
}
