/**************************************************************************/
/* test_number_entry.cpp                                                  */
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
 * @file test_number_entry.cpp
 * @brief Checks the field an exact number is typed into.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/number_entry.hpp"

namespace
{
    constexpr SushiDSP::ParameterDescriptor K_LEVEL = {
        "level", "Level", -24.0f, 24.0f, 0.0f, SushiDSP::ParamKind::Decibel, "dB"};

    constexpr ui::Vec2 K_AT{200.0f, 200.0f};

    /// @brief Holds the number of a level.
    class Small_NumberEntry : public ::testing::Test
    {
        protected:
            float value_ = 0.0f;
            bool changed_ = false;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    changed_ = ui::value_reading(canvas, "level", K_AT,
                                                 ui::value_text(K_LEVEL, value_), {}, K_LEVEL,
                                                 value_) ||
                               changed_;
                }};
    };
} // namespace

TEST_F(Small_NumberEntry, ADoubleClickOnTheNumberTakesATypedOne)
{
    screen_.double_click(screen_.place_of("+0.0 dB"));

    screen_.type("-7.5");
    screen_.press(ImGuiKey_Enter);

    EXPECT_TRUE(changed_);
    EXPECT_FLOAT_EQ(value_, -7.5f);
    EXPECT_FALSE(screen_.shows("-24.0 dB to +24.0 dB"));
}

TEST_F(Small_NumberEntry, OneClickOpensNoField)
{
    screen_.click("+0.0 dB");

    EXPECT_FALSE(screen_.shows("-24.0 dB to +24.0 dB"));
}

TEST_F(Small_NumberEntry, ATextThatIsNoNumberKeepsTheFieldOpen)
{
    screen_.double_click(screen_.place_of("+0.0 dB"));

    screen_.type("loud");
    screen_.press(ImGuiKey_Enter);

    EXPECT_FALSE(changed_);
    EXPECT_TRUE(screen_.shows("This is no number"));
}

TEST_F(Small_NumberEntry, EscapeLeavesTheValue)
{
    screen_.double_click(screen_.place_of("+0.0 dB"));

    screen_.type("5");
    screen_.press(ImGuiKey_Escape);

    EXPECT_EQ(value_, 0.0f);
}
