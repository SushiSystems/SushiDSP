/**************************************************************************/
/* test_head_front.cpp                                                    */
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
 * @file test_head_front.cpp
 * @brief Tests ui::HeadFront: where it puts the plate, the band and a control's words.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <set>
#include <string>
#include <utility>

#include "ui/amplifier_panels.hpp"
#include "ui/head_front.hpp"

namespace
{
    /// @brief Starts a head with a front panel of a height.
    ui::HeadFront front_of(float height)
    {
        return ui::HeadFront("test.head", ui::PanelSkin{}, height, 14.0f);
    }

    /// @brief Returns a knob of a front.
    ui::ControlPlacement knob(const char* id, ui::Vec2 centre)
    {
        return {id, ui::ControlKind::Knob, centre, 20.0f, "Word"};
    }

    /// @brief Returns where a parameter's control stands from a panel's left and lower edges.
    std::pair<float, float> from_the_foot(const ui::PanelDescriptor& panel,
                                          const std::string& param_id)
    {
        for (const ui::ControlPlacement& control : panel.controls)
        {
            if (param_id == control.param_id)
            {
                return {control.centre.x, panel.size.y - control.centre.y};
            }
        }
        return {-1.0f, -1.0f};
    }
} // namespace

TEST(Small_HeadFront, AControlIsMeasuredFromThePlatesUpperEdge)
{
    ui::HeadFront head = front_of(110.0f);

    head.place(knob("gain", {300.0f, 44.0f}));

    const ui::PanelDescriptor panel = head.finish();
    EXPECT_FLOAT_EQ(panel.controls.front().centre.y, panel.plate_y + 44.0f);
}

TEST(Small_HeadFront, ACaptionWithoutAHeightStandsUnderItsControl)
{
    ui::HeadFront head = front_of(110.0f);

    head.place(knob("gain", {300.0f, 44.0f}));

    const ui::ControlPlacement placed = head.finish().controls.front();
    EXPECT_GT(placed.caption_y, placed.centre.y + placed.size);
}

TEST(Small_HeadFront, ACaptionWithAHeightKeepsItOnThePlate)
{
    ui::HeadFront head = front_of(110.0f);
    ui::ControlPlacement control = knob("gain", {300.0f, 60.0f});
    control.caption_y = 12.0f;

    head.place(control);

    const ui::PanelDescriptor panel = head.finish();
    EXPECT_FLOAT_EQ(panel.controls.front().caption_y, panel.plate_y + 12.0f);
}

TEST(Small_HeadFront, ATallFrontMakesATallerHead)
{
    EXPECT_GT(front_of(300.0f).finish().size.y, front_of(100.0f).finish().size.y);
}

TEST(Small_HeadFront, ARearControlStandsUnderTheFrontPanel)
{
    ui::HeadFront head = front_of(110.0f);

    head.place_rear(knob("presence", {}), 300.0f);

    const ui::PanelDescriptor panel = head.finish();
    EXPECT_GT(panel.controls.front().centre.y, panel.plate_y + 110.0f);
}

TEST(Small_HeadFront, TheTrimAndTheLevelStandInOnePlaceOnEveryHead)
{
    std::set<std::pair<float, float>> trims;
    std::set<std::pair<float, float>> levels;
    for (const ui::PanelDescriptor& panel : ui::amplifier_panels())
    {
        trims.insert(from_the_foot(panel, "input_trim"));
        levels.insert(from_the_foot(panel, "output"));
    }

    EXPECT_EQ(trims.size(), 1u);
    EXPECT_EQ(levels.size(), 1u);
}
