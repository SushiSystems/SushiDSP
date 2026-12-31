/**************************************************************************/
/* test_cabinet_shape.cpp                                                 */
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
 * @file test_cabinet_shape.cpp
 * @brief Tests how the box of a recipe stands in a room.
 * @author Mustafa Garip
 */

#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "cabinet_shape.hpp"

namespace
{
    /// @brief Returns a room with a 4x12 as cabinet 7, its middle that high.
    SushiDSP::Room::Arrangement room_with_a_cabinet(double height_m)
    {
        SushiDSP::Room::Arrangement room;
        std::string refusal;
        room.add_source({7, {{1.0, 1.25, height_m}, 0.0}, SushiDSP::room::K_CABINET4X12}, refusal);
        return room;
    }
} // namespace

TEST(Small_CabinetShape, TheDistanceOfTheSpeakersReachesTheRoom)
{
    SushiDSP::CabinetBuild build = SushiDSP::build_of(SushiDSP::CabinetLayout::TwoByTwelve);
    build.spacing_m = 0.36f;

    EXPECT_DOUBLE_EQ(geometry_of(build).driver_spacing_m, 0.36);
}

TEST(Small_CabinetShape, ACabinetOnTheFloorStandsOnItInItsNewBox)
{
    SushiDSP::Room::Arrangement room =
        room_with_a_cabinet(0.5 * SushiDSP::room::K_CABINET4X12.height_m);

    fit_box(room, 7, SushiDSP::room::K_CABINET1X12);

    EXPECT_DOUBLE_EQ(room.find_source(7)->pose.position.z,
                     0.5 * SushiDSP::room::K_CABINET1X12.height_m);
}

TEST(Small_CabinetShape, ACabinetOnAStandKeepsItsStand)
{
    SushiDSP::Room::Arrangement room =
        room_with_a_cabinet(0.75 + 0.5 * SushiDSP::room::K_CABINET4X12.height_m);

    fit_box(room, 7, SushiDSP::room::K_CABINET1X12);

    EXPECT_DOUBLE_EQ(room.find_source(7)->pose.position.z,
                     0.75 + 0.5 * SushiDSP::room::K_CABINET1X12.height_m);
}
