/**************************************************************************/
/* test_panel_switches.cpp                                                */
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
 * @file test_panel_switches.cpp
 * @brief Tests where a lever's tip stands at each step and which step a point is beside.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "ui/panel_switches.hpp"

namespace
{
    constexpr ui::Rect K_UPRIGHT{100.0f, 100.0f, 16.0f, 40.0f};
    constexpr ui::Rect K_LYING{100.0f, 100.0f, 40.0f, 16.0f};
} // namespace

TEST(Small_PanelSwitches, AnUpLeversFirstStepIsAtTheBottom)
{
    EXPECT_FLOAT_EQ(ui::lever_tip(K_UPRIGHT, ui::StepWay::Up, 3, 0).y, 140.0f);
    EXPECT_FLOAT_EQ(ui::lever_tip(K_UPRIGHT, ui::StepWay::Up, 3, 2).y, 100.0f);
}

TEST(Small_PanelSwitches, ADownLeversFirstStepIsAtTheTop)
{
    EXPECT_FLOAT_EQ(ui::lever_tip(K_UPRIGHT, ui::StepWay::Down, 3, 0).y, 100.0f);
    EXPECT_FLOAT_EQ(ui::lever_tip(K_UPRIGHT, ui::StepWay::Down, 3, 1).y, 120.0f);
}

TEST(Small_PanelSwitches, ALeftLeversFirstStepIsAtTheRight)
{
    EXPECT_FLOAT_EQ(ui::lever_tip(K_LYING, ui::StepWay::Left, 3, 0).x, 140.0f);
    EXPECT_FLOAT_EQ(ui::lever_tip(K_LYING, ui::StepWay::Left, 3, 2).x, 100.0f);
}

TEST(Small_PanelSwitches, APointIsBesideTheNearestStep)
{
    EXPECT_EQ(ui::step_beside(K_UPRIGHT, ui::StepWay::Down, 3, {108.0f, 104.0f}), 0);
    EXPECT_EQ(ui::step_beside(K_UPRIGHT, ui::StepWay::Down, 3, {108.0f, 117.0f}), 1);
    EXPECT_EQ(ui::step_beside(K_UPRIGHT, ui::StepWay::Up, 3, {108.0f, 104.0f}), 2);
    EXPECT_EQ(ui::step_beside(K_LYING, ui::StepWay::Left, 3, {103.0f, 108.0f}), 2);
}

TEST(Small_PanelSwitches, APointPastALeversEndIsBesideItsLastStep)
{
    EXPECT_EQ(ui::step_beside(K_UPRIGHT, ui::StepWay::Down, 3, {108.0f, 900.0f}), 2);
}
