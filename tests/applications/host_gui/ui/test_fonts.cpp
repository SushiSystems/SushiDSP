/**************************************************************************/
/* test_fonts.cpp                                                         */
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
 * @file test_fonts.cpp
 * @brief Checks which baked font a text is drawn with.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "ui/fonts.hpp"

namespace
{
    /// @brief Holds an ImGui context with fonts of its own, and forgets them after the case.
    class Medium_Fonts : public ::testing::Test
    {
        protected:
            Medium_Fonts() : context_(ImGui::CreateContext())
            {
            }

            ~Medium_Fonts() override
            {
                ui::load_fonts("no such folder", 1.0f);
                ImGui::DestroyContext(context_);
            }

            ImGuiContext* context_;
    };
} // namespace

TEST_F(Medium_Fonts, AFolderWithoutTheFontsLeavesTheBuiltInOne)
{
    ui::load_fonts("no such folder", 1.0f);

    EXPECT_EQ(ImGui::GetIO().Fonts->Fonts.Size, 1);
    EXPECT_EQ(ui::font_for(ui::FontFace::Condensed, 23.0f), ImGui::GetIO().Fonts->Fonts[0]);
}

TEST_F(Medium_Fonts, ATextIsDrawnWithABakeOfAboutItsSizeOrLarger)
{
    ui::load_fonts(SUSHIDSP_FONT_DIR, 1.0f);

    EXPECT_GE(ui::font_for(ui::FontFace::Condensed, 22.0f)->LegacySize, 0.94f * 22.0f);
    EXPECT_GE(ui::font_for(ui::FontFace::Regular, 13.0f)->LegacySize, 0.94f * 13.0f);
}

TEST_F(Medium_Fonts, ATextLargerThanEveryBakeTakesTheLargest)
{
    ui::load_fonts(SUSHIDSP_FONT_DIR, 1.0f);

    EXPECT_EQ(ui::font_for(ui::FontFace::Condensed, 500.0f)->LegacySize, 78.0f);
}
