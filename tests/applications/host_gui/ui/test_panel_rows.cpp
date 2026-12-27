/**************************************************************************/
/* test_panel_rows.cpp                                                    */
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
 * @file test_panel_rows.cpp
 * @brief Tests that a row places its controls at equal steps.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <vector>

#include "ui/panel_rows.hpp"

namespace
{
    constexpr ui::Row K_ROW{100.0f, 300.0f, 50.0f, 80.0f};
} // namespace

TEST(Small_PanelRows, ControlsStandAtEqualStepsFromOneEndToTheOther)
{
    std::vector<ui::ControlPlacement> controls;

    ui::place_row(controls, K_ROW, {{"a", "A", 20.0f}, {"b", "B", 20.0f}, {"c", "C", 20.0f}});

    ASSERT_EQ(controls.size(), 3u);
    EXPECT_FLOAT_EQ(controls[0].centre.x, 100.0f);
    EXPECT_FLOAT_EQ(controls[1].centre.x, 200.0f);
    EXPECT_FLOAT_EQ(controls[2].centre.x, 300.0f);
}

TEST(Small_PanelRows, ASingleControlStandsAtTheRowsStart)
{
    std::vector<ui::ControlPlacement> controls;

    ui::place_row(controls, K_ROW, {{"a", "A", 20.0f}});

    EXPECT_FLOAT_EQ(controls.at(0).centre.x, 100.0f);
}

TEST(Small_PanelRows, AControlKeepsItsKindItsCaptionAndTheRowsHeights)
{
    std::vector<ui::ControlPlacement> controls;

    ui::place_row(controls, K_ROW, {{"switch", "Bright", 24.0f, ui::ControlKind::Rocker}});

    EXPECT_STREQ(controls.at(0).param_id, "switch");
    EXPECT_EQ(controls.at(0).caption, "Bright");
    EXPECT_EQ(controls.at(0).kind, ui::ControlKind::Rocker);
    EXPECT_FLOAT_EQ(controls.at(0).centre.y, 50.0f);
    EXPECT_FLOAT_EQ(controls.at(0).caption_y, 80.0f);
}
