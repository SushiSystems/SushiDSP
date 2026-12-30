/**************************************************************************/
/* test_tool_window.cpp                                                   */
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
 * @file test_tool_window.cpp
 * @brief Tests the small window that floats over a page.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>
#include <imgui.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/tool_window.hpp"

namespace
{
    constexpr ui::Rect K_PLACE{100.0f, 100.0f, 200.0f, 150.0f};

    /// @brief Holds an open window with a word in it.
    class Small_ToolWindow : public ::testing::Test
    {
        protected:
            /// @brief Draws the window while it is open.
            void draw(const ui::Canvas& canvas)
            {
                if (!is_open_)
                {
                    return;
                }
                const ui::ToolWindow window(canvas, "Tool###tool", K_PLACE, is_open_);
                window.canvas().text({20.0f, 40.0f}, "inside", {});
                right_ = ImGui::GetWindowPos().x + ImGui::GetWindowSize().x;
            }

            bool is_open_ = true;
            float right_ = 0.0f;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    draw(canvas);
                                                }};
    };
} // namespace

TEST_F(Small_ToolWindow, ItsTitleMovesIt)
{
    const ui::Vec2 before = screen_.place_of("inside");
    const ui::Vec2 title = screen_.place_of("Tool");

    screen_.drag(title, {title.x + 50.0f, title.y + 30.0f});

    EXPECT_NEAR(screen_.place_of("inside").x, before.x + 50.0f, 1.0f);
    EXPECT_NEAR(screen_.place_of("inside").y, before.y + 30.0f, 1.0f);
}

TEST_F(Small_ToolWindow, ItsCrossClosesIt)
{
    const ui::Vec2 title = screen_.place_of("Tool");

    screen_.click(
        ui::Vec2{right_ - ImGui::GetStyle().FramePadding.x - 0.5f * ImGui::GetFontSize(), title.y});

    EXPECT_FALSE(is_open_);
}
