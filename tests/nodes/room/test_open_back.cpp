/**************************************************************************/
/* test_open_back.cpp                                                     */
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
 * @file test_open_back.cpp
 * @brief Tests what leaves the back of an open cabinet.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>
#include <SushiDSP/nodes/room/open_back.hpp>

namespace
{
    /// @brief Returns a 1x12 with that much of its back open.
    SushiDSP::room::CabinetGeometry box(double opening)
    {
        SushiDSP::room::CabinetGeometry geometry = SushiDSP::room::K_CABINET1X12;
        geometry.back_opening = opening;
        return geometry;
    }
} // namespace

TEST(Small_OpenBack, NothingLeavesTheBackOfAClosedBox)
{
    const SushiDSP::room::OpenBack back(box(0.0));

    EXPECT_FALSE(back.is_open());
    EXPECT_EQ(back.strength(125.0), 0.0);
}

TEST(Small_OpenBack, ASlowMoveOfTheConeLeavesTheBackWhole)
{
    // Far under the box's resonance the air moves as one, whatever the opening's size.
    EXPECT_GT(SushiDSP::room::OpenBack(box(0.3)).strength(1.0), 0.999);
}

TEST(Small_OpenBack, ASmallerOpeningLetsLessOut)
{
    EXPECT_LT(SushiDSP::room::OpenBack(box(0.2)).strength(500.0),
              SushiDSP::room::OpenBack(box(1.0)).strength(500.0));
}

TEST(Small_OpenBack, TheMagnetsKeepTheTrebleIn)
{
    const SushiDSP::room::OpenBack back(box(1.0));

    EXPECT_LT(back.strength(4000.0), 0.25 * back.strength(500.0));
}
