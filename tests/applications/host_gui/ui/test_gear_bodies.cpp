/**************************************************************************/
/* test_gear_bodies.cpp                                                   */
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
 * @file test_gear_bodies.cpp
 * @brief Checks where each shape of gear is switched and which shapes stand in a row.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "ui/gear_bodies.hpp"
#include "ui/panel_rows.hpp"

using ui::PanelShape;

TEST(Small_GearBodies, OnlyAHeadsFrontAndAPedalCarryASwitch)
{
    ui::PanelDescriptor panel;
    panel.power.centre = {100.0f, 50.0f};
    panel.power.size = 20.0f;

    EXPECT_TRUE(ui::body_of(PanelShape::Head).power_area(panel).has_value());
    EXPECT_TRUE(ui::body_of(PanelShape::Pedal).power_area(panel).has_value());
    EXPECT_FALSE(ui::body_of(PanelShape::Back).power_area(panel).has_value());
    EXPECT_FALSE(ui::body_of(PanelShape::Rack).power_area(panel).has_value());
}

TEST(Small_GearBodies, AHeadIsSwitchedWhereItsPanelPutsTheSwitch)
{
    ui::PanelDescriptor panel;
    panel.power.centre = {100.0f, 50.0f};
    panel.power.size = 20.0f;

    const std::optional<ui::Rect> area = ui::body_of(PanelShape::Head).power_area(panel);

    ASSERT_TRUE(area.has_value());
    EXPECT_FLOAT_EQ(area->centre().x, 100.0f);
    EXPECT_FLOAT_EQ(area->centre().y, 50.0f);
}

TEST(Small_GearBodies, APedalIsSwitchedInsideItsOwnFront)
{
    const std::optional<ui::Rect> area = ui::body_of(PanelShape::Pedal).power_area({});

    ASSERT_TRUE(area.has_value());
    EXPECT_GE(area->x, 0.0f);
    EXPECT_LE(area->x + area->w, ui::K_PEDAL_SIZE.x);
    EXPECT_LE(area->y + area->h, ui::K_PEDAL_SIZE.y);
}

TEST(Small_GearBodies, OnlyPedalsStandInARow)
{
    EXPECT_TRUE(ui::body_of(PanelShape::Pedal).stands_in_row);
    EXPECT_FALSE(ui::body_of(PanelShape::Head).stands_in_row);
    EXPECT_FALSE(ui::body_of(PanelShape::Back).stands_in_row);
    EXPECT_FALSE(ui::body_of(PanelShape::Rack).stands_in_row);
}

TEST(Small_GearBodies, ACabinetTwiceAsLargeIsDrawnTwiceAsLarge)
{
    const SushiDSP::room::CabinetGeometry box = SushiDSP::room::K_CABINET1X12;
    SushiDSP::room::CabinetGeometry twice = box;
    twice.baffle_width_m *= 2.0;
    twice.height_m *= 2.0;

    EXPECT_FLOAT_EQ(ui::cabinet_extent(twice).x, 2.0f * ui::cabinet_extent(box).x);
    EXPECT_FLOAT_EQ(ui::cabinet_extent(twice).y, 2.0f * ui::cabinet_extent(box).y);
}
