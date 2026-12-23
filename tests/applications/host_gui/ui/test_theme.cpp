/**************************************************************************/
/* test_theme.cpp                                                         */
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
 * @file test_theme.cpp
 * @brief Checks the two looks.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>

#include <gtest/gtest.h>
#include <imgui.h>

#include "ui/theme.hpp"

namespace
{
    /// @brief Holds the contrast WCAG 2.1 asks of body text, success criterion 1.4.3.
    constexpr double K_READABLE = 4.5;

    /// @brief Returns a color's relative luminance as WCAG 2.1 defines it.
    double luminance(ui::Color color)
    {
        const auto channel = [color](int shift)
        {
            const double value = static_cast<double>((color >> shift) & 0xFFu) / 255.0;
            return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
        };
        return 0.2126 * channel(24) + 0.7152 * channel(16) + 0.0722 * channel(8);
    }

    /// @brief Returns the contrast of two colors, from 1 to 21.
    double contrast(ui::Color first, ui::Color second)
    {
        const double a = luminance(first);
        const double b = luminance(second);
        return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
    }

    /// @brief Runs a case once per look and puts the first look back after it.
    class Small_Theme : public ::testing::TestWithParam<ui::ThemeKind>
    {
        protected:
            ~Small_Theme() override
            {
                ui::set_theme(ui::ThemeKind::Urushi);
            }
    };
} // namespace

TEST_P(Small_Theme, AChosenLookIsThePaletteViewsRead)
{
    ui::set_theme(GetParam());

    EXPECT_EQ(ui::theme(), GetParam());
    EXPECT_EQ(&ui::palette(), &ui::palette_of(GetParam()));
}

TEST_P(Small_Theme, TextIsReadableOnEverySurfaceItStandsOn)
{
    const ui::Palette& colors = ui::palette_of(GetParam());

    EXPECT_GE(contrast(colors.ink, colors.background), K_READABLE);
    EXPECT_GE(contrast(colors.ink, colors.bar), K_READABLE);
    EXPECT_GE(contrast(colors.ink, colors.panel), K_READABLE);
    EXPECT_GE(contrast(colors.ink, colors.well), K_READABLE);
    EXPECT_GE(contrast(colors.ink, colors.button), K_READABLE);
}

TEST_P(Small_Theme, SecondaryTextIsReadableOnTheBarsAndThePanes)
{
    const ui::Palette& colors = ui::palette_of(GetParam());

    EXPECT_GE(contrast(colors.dim, colors.bar), K_READABLE);
    EXPECT_GE(contrast(colors.dim, colors.panel), K_READABLE);
}

INSTANTIATE_TEST_SUITE_P(Looks, Small_Theme,
                         ::testing::Values(ui::ThemeKind::Urushi, ui::ThemeKind::Hinoki));

TEST(Small_ThemeStyle, AWindowTwiceAsLargeHasSpacesTwiceAsLarge)
{
    ImGuiContext* const context = ImGui::CreateContext();
    ui::apply_theme(1.0f);
    const float before = ImGui::GetStyle().ItemSpacing.x;

    ui::apply_theme(2.0f);

    EXPECT_FLOAT_EQ(ImGui::GetStyle().ItemSpacing.x, 2.0f * before);
    ImGui::DestroyContext(context);
}
