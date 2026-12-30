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
} // namespace

TEST(Small_HeadFront, AControlIsMeasuredFromThePlatesUpperEdge)
{
    ui::HeadFront head = front_of(110.0f);

    head.place(knob("gain", {300.0f, 44.0f}));

    const ui::PanelDescriptor panel = head.panel();
    EXPECT_FLOAT_EQ(panel.controls.front().centre.y, panel.plate_y + 44.0f);
}

TEST(Small_HeadFront, ACaptionWithoutAHeightStandsUnderItsControl)
{
    ui::HeadFront head = front_of(110.0f);

    head.place(knob("gain", {300.0f, 44.0f}));

    const ui::ControlPlacement placed = head.panel().controls.front();
    EXPECT_GT(placed.caption_y, placed.centre.y + placed.size);
}

TEST(Small_HeadFront, ACaptionWithAHeightKeepsItOnThePlate)
{
    ui::HeadFront head = front_of(110.0f);
    ui::ControlPlacement control = knob("gain", {300.0f, 60.0f});
    control.caption_y = 12.0f;

    head.place(control);

    const ui::PanelDescriptor panel = head.panel();
    EXPECT_FLOAT_EQ(panel.controls.front().caption_y, panel.plate_y + 12.0f);
}

TEST(Small_HeadFront, ATallFrontMakesATallerHead)
{
    EXPECT_GT(front_of(300.0f).panel().size.y, front_of(100.0f).panel().size.y);
}
