/**************************************************************************/
/* test_cabinet_picture.cpp                                               */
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
 * @file test_cabinet_picture.cpp
 * @brief Checks the still picture of a cabinet.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>
#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "cabinet_shape.hpp"
#include "ui/cabinet_finish.hpp"
#include "ui/cabinet_picture.hpp"

namespace
{
    /// @brief Holds an amplifier's colors that no covering has.
    constexpr ui::PanelSkin K_AMPLIFIER{1, 2, 3, 4, 5, 6};
} // namespace

TEST(Small_CabinetPicture, ARecipeIsShownInItsOwnBoxAndCovering)
{
    SushiDSP::CabinetDesign design;
    design.build = SushiDSP::build_of(SushiDSP::CabinetLayout::TwoByTen);
    design.finish = "cream";

    const ui::CabinetPicture picture =
        ui::picture_of(design, StockCabinet::FourByTwelve, K_AMPLIFIER);

    EXPECT_TRUE(same_geometry(picture.geometry, geometry_of(*design.build)));
    EXPECT_EQ(picture.dress.body, ui::skin_of("cream", K_AMPLIFIER).body);
}

TEST(Small_CabinetPicture, ACabinetOfRecordingsIsShownInTheBoxOfItsRoom)
{
    const ui::CabinetPicture picture =
        ui::picture_of(SushiDSP::cabinet_of("a.wav"), StockCabinet::TwoByTwelve, K_AMPLIFIER);

    EXPECT_TRUE(same_geometry(picture.geometry, SushiDSP::room::K_CABINET2X12));
    EXPECT_EQ(picture.dress.body, K_AMPLIFIER.body);
}
