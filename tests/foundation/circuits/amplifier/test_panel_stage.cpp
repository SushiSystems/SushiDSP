/**************************************************************************/
/* test_panel_stage.cpp                                                   */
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
 * @file test_panel_stage.cpp
 * @brief Tests how a stage reads the panel's values.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>

namespace
{
    /// @brief A knob, a switch that is off, one that is on, and a choice on its third step.
    constexpr float K_VALUES[] = {0.3f, 0.0f, 1.0f, 2.0f};
} // namespace

TEST(Small_PanelStage, AKnobReadsTheValueAtItsIndex)
{
    EXPECT_EQ(SushiDSP::PanelValues(K_VALUES)[0], 0.3f);
}

TEST(Small_PanelStage, ASwitchIsOnFromItsMiddleUp)
{
    const SushiDSP::PanelValues panel(K_VALUES);

    EXPECT_FALSE(panel.is_on(1));
    EXPECT_TRUE(panel.is_on(2));
}

TEST(Small_PanelStage, AChoiceReadsItsStep)
{
    const SushiDSP::PanelValues panel(K_VALUES);

    EXPECT_EQ(panel.choice(1), 0u);
    EXPECT_EQ(panel.choice(3), 2u);
}
