/**************************************************************************/
/* test_furniture_model.cpp                                               */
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
 * @file test_furniture_model.cpp
 * @brief Checks that furniture is drawn on the floor its absorption is spread around.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/furniture.hpp>

#include "ui/furniture_model.hpp"

namespace
{
    using SushiDSP::room::FurnitureId;
    using SushiDSP::room::K_FURNITURE_COUNT;

    /// @brief Holds the slack for the sums the corners are built from, in metres.
    constexpr double K_SLACK_M = 1e-6;

    /// @brief Holds how far a shape reaches from the middle of its place, and its lowest point.
    struct Reach
    {
            double x = 0.0;      ///< Holds the farthest corner along x.
            double y = 0.0;      ///< Holds the farthest corner along y.
            double bottom = 0.0; ///< Holds the lowest corner.
    };

    /// @brief Measures the boxes of an object that stands at the origin.
    Reach reach_of(const ui::SceneObject& object)
    {
        Reach reach;
        for (const ui::ScenePiece& piece : object.pieces)
        {
            if (const auto* box = std::get_if<ui::BoxPiece>(&piece))
            {
                for (const ui::Point3& corner : box->corners)
                {
                    reach.x = std::max(reach.x, std::fabs(corner.x));
                    reach.y = std::max(reach.y, std::fabs(corner.y));
                    reach.bottom = std::min(reach.bottom, corner.z);
                }
            }
        }
        return reach;
    }

    /// @brief Lists every furniture row.
    std::vector<FurnitureId> every_row()
    {
        std::vector<FurnitureId> rows;
        for (std::size_t row = 0; row < K_FURNITURE_COUNT; ++row)
        {
            rows.push_back(static_cast<FurnitureId>(row));
        }
        return rows;
    }

    /// @brief Names a case after its row, letters only.
    std::string row_name(const ::testing::TestParamInfo<FurnitureId>& info)
    {
        std::string name = SushiDSP::room::furniture(info.param).key;
        name.erase(std::remove(name.begin(), name.end(), '_'), name.end());
        return name;
    }

    class Small_FurnitureModel : public ::testing::TestWithParam<FurnitureId>
    {
    };
} // namespace

TEST_P(Small_FurnitureModel, AFurnishingIsDrawnOverItsNominalFloorArea)
{
    const auto& box = SushiDSP::room::furniture(GetParam()).box_m;
    const Reach reach = reach_of(ui::furniture_object(GetParam(), {}));
    EXPECT_LE(reach.x, 0.5 * static_cast<double>(box[0]) + K_SLACK_M);
    EXPECT_LE(reach.y, 0.5 * static_cast<double>(box[1]) + K_SLACK_M);
}

TEST_P(Small_FurnitureModel, AFurnishingStandsOnTheFloor)
{
    EXPECT_NEAR(reach_of(ui::furniture_object(GetParam(), {})).bottom, 0.0, K_SLACK_M);
}

INSTANTIATE_TEST_SUITE_P(Rows, Small_FurnitureModel, ::testing::ValuesIn(every_row()), row_name);
