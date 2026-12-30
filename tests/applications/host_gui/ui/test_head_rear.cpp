/**************************************************************************/
/* test_head_rear.cpp                                                     */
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
 * @file test_head_rear.cpp
 * @brief Tests the builder of an amplifier head's rear panel.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <set>
#include <string>
#include <utility>

#include "ui/amplifier_panels.hpp"
#include "ui/head_rear.hpp"

namespace
{
    /// @brief Returns a front for a rear to be built from.
    ui::PanelDescriptor front()
    {
        ui::PanelDescriptor panel;
        panel.descriptor_id = "test.head";
        panel.shape = ui::PanelShape::Head;
        panel.size = {1000.0f, 430.0f};
        return panel;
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

TEST(Small_HeadRear, ARearIsAsLargeAsItsFront)
{
    const ui::PanelDescriptor rear = ui::HeadRear(front()).finish();

    EXPECT_FLOAT_EQ(rear.size.x, 1000.0f);
    EXPECT_FLOAT_EQ(rear.size.y, 430.0f);
}

TEST(Small_HeadRear, AControlStandsOnThePlate)
{
    ui::HeadRear head(front());

    head.place({"presence", ui::ControlKind::Knob, {}, 30.0f, "Presence"}, 300.0f);

    const ui::PanelDescriptor rear = head.finish();
    EXPECT_FLOAT_EQ(rear.controls.front().centre.x, 300.0f);
    EXPECT_GT(rear.controls.front().centre.y, rear.plate_y);
    EXPECT_LT(rear.controls.front().caption_y, rear.size.y);
}

TEST(Small_HeadRear, TheTrimAndTheLevelStandInOnePlaceOnEveryAmplifier)
{
    std::set<std::pair<float, float>> trims;
    std::set<std::pair<float, float>> levels;
    for (const ui::HeadPanels& head : ui::amplifier_panels())
    {
        trims.insert(from_the_foot(head.rear, "input_trim"));
        levels.insert(from_the_foot(head.rear, "output"));
    }

    EXPECT_EQ(trims.size(), 1u);
    EXPECT_EQ(levels.size(), 1u);
    EXPECT_EQ(trims.count({-1.0f, -1.0f}) + levels.count({-1.0f, -1.0f}), 0u);
}
