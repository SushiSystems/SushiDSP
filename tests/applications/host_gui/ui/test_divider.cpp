/**************************************************************************/
/* test_divider.cpp                                                       */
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
 * @file test_divider.cpp
 * @brief Checks that a divider follows the pointer and stops at the panes' limits.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/divider.hpp"

namespace
{
    constexpr ui::Vec2 K_GRIP{306.0f, 200.0f};

    /// @brief Holds a pane of 300 pixels with a divider at its right edge.
    class Small_Divider : public ::testing::Test
    {
        protected:
            float size_ = 300.0f;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas&)
                {
                    ImGui::SetCursorScreenPos(ImVec2(300.0f, 0.0f));
                    ui::DrawDivider("divider", ui::DividerAxis::Vertical, size_, 1000.0f,
                                    {120.0f, 160.0f}, false);
                }};
    };
} // namespace

TEST_F(Small_Divider, TheSizeFollowsThePointer)
{
    screen_.drag(K_GRIP, {K_GRIP.x + 80.0f, K_GRIP.y});

    EXPECT_FLOAT_EQ(size_, 380.0f);
}

TEST_F(Small_Divider, ThePaneNeverGetsSmallerThanItsLimit)
{
    screen_.drag(K_GRIP, {0.0f, K_GRIP.y});

    EXPECT_FLOAT_EQ(size_, 120.0f);
}
