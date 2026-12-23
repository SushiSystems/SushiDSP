/**************************************************************************/
/* test_field_frame.cpp                                                   */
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
 * @file test_field_frame.cpp
 * @brief Checks that a field fills the frame it is given.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/field_frame.hpp"

TEST(Small_FieldFrame, AFieldFillsItsFrame)
{
    constexpr ui::Rect K_PLACE{100.0f, 60.0f, 78.0f, 40.0f};
    float value = 120.0f;
    ImVec2 low;
    ImVec2 high;
    const TestSupport::InMemoryScreen screen(
        [&](const ui::Canvas& canvas)
        {
            const ui::FieldFrame frame(canvas, K_PLACE);
            ImGui::DragFloat("##value", &value);
            low = ImGui::GetItemRectMin();
            high = ImGui::GetItemRectMax();
        });

    EXPECT_FLOAT_EQ(low.x, K_PLACE.x);
    EXPECT_FLOAT_EQ(low.y, K_PLACE.y);
    EXPECT_FLOAT_EQ(high.x - low.x, K_PLACE.w);
    EXPECT_FLOAT_EQ(high.y - low.y, K_PLACE.h);
}
