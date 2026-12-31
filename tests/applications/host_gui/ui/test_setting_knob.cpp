/**************************************************************************/
/* test_setting_knob.cpp                                                  */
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
 * @file test_setting_knob.cpp
 * @brief Tests the knob that turns one number of a recipe.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/setting_knob.hpp"

namespace
{
    constexpr ui::Vec2 K_AT{200.0f, 200.0f};

    /// @brief Holds a corner of a cut, where 0 is no cut.
    struct Cut
    {
            float corner_hz = 0.0f;
    };

    constexpr ui::SettingKnob<Cut> K_CORNER{
        {"corner", "Corner", 20.0f, 500.0f, 20.0f, SushiDSP::ParamKind::Logarithmic, "Hz"},
        &Cut::corner_hz,
        true};

    /// @brief Holds the knob of a cut.
    class Small_SettingKnob : public ::testing::Test
    {
        protected:
            Cut cut_;
            bool changed_ = false;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    changed_ = ui::turn_setting(canvas, K_AT, K_CORNER, cut_) || changed_;
                }};
    };
} // namespace

TEST_F(Small_SettingKnob, ACutAtRestReadsOff)
{
    EXPECT_TRUE(screen_.shows("off"));
    EXPECT_FALSE(changed_);
}

TEST_F(Small_SettingKnob, TurningItWritesTheSetting)
{
    screen_.drag(K_AT, {K_AT.x, K_AT.y - 40.0f});

    EXPECT_TRUE(changed_);
    EXPECT_GT(cut_.corner_hz, 20.0f);
}

TEST_F(Small_SettingKnob, TurningItBackToTheStopSwitchesTheCutOff)
{
    cut_.corner_hz = 30.0f;

    screen_.drag(K_AT, {K_AT.x, K_AT.y + 300.0f});

    EXPECT_EQ(cut_.corner_hz, 0.0f);
}
