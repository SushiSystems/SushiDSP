/**************************************************************************/
/* test_cabinet_model.cpp                                                 */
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
 * @file test_cabinet_model.cpp
 * @brief Checks the shape a cabinet is drawn with.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "ui/cabinet_model.hpp"

namespace
{
    using SushiDSP::Room::SourcePlacement;

    /// @brief Holds the slack for the sums the corners are built from, in metres.
    constexpr double K_SLACK_M = 1.0e-9;

    /// @brief Returns the middle of an outline.
    ui::Point3 middle_of(const std::vector<ui::Point3>& outline)
    {
        ui::Point3 middle;
        for (const ui::Point3& point : outline)
        {
            middle.x += point.x / static_cast<double>(outline.size());
            middle.y += point.y / static_cast<double>(outline.size());
            middle.z += point.z / static_cast<double>(outline.size());
        }
        return middle;
    }

    /// @brief Counts the round shapes of a 1x12 that are seen from behind.
    std::ptrdiff_t round_shapes_behind(double back_opening)
    {
        SushiDSP::room::CabinetGeometry box = SushiDSP::room::K_CABINET1X12;
        box.back_opening = back_opening;
        const SourcePlacement placed{0, {{0.0, 0.0, 0.0}, 0.0}, box};
        const ui::SceneObject cabinet = ui::cabinet_object(placed, {}, {});
        return std::count_if(cabinet.pieces.begin(), cabinet.pieces.end(),
                             [](const ui::ScenePiece& piece)
                             {
                                 const auto* const flat = std::get_if<ui::DecalPiece>(&piece);
                                 return flat != nullptr && flat->corners.size() > 4 &&
                                        flat->facing.x < 0.0;
                             });
    }
} // namespace

TEST(Small_CabinetModel, TheMagnetsShowThroughAnOpenBackOnly)
{
    EXPECT_EQ(round_shapes_behind(0.0), 0);
    EXPECT_GT(round_shapes_behind(0.5), 0);
}

TEST(Small_CabinetModel, TwoSpeakersStandAsFarApartAsTheBoxSays)
{
    SushiDSP::room::CabinetGeometry box = SushiDSP::room::K_CABINET2X12;
    box.driver_spacing_m = 0.41;
    const SourcePlacement placed = ui::standing_cabinet(box);

    const ui::Point3 left = middle_of(ui::speaker_rim(placed, 0));
    const ui::Point3 right = middle_of(ui::speaker_rim(placed, 1));

    EXPECT_NEAR(std::hypot(left.x - right.x, left.y - right.y), 0.41, K_SLACK_M);
}

TEST(Small_CabinetModel, AStandingCabinetTouchesTheFloor)
{
    const SourcePlacement placed = ui::standing_cabinet(SushiDSP::room::K_CABINET4X12);

    EXPECT_DOUBLE_EQ(placed.pose.position.z, 0.5 * SushiDSP::room::K_CABINET4X12.height_m);
}
