/**************************************************************************/
/* test_gear_lighting.cpp                                                 */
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
 * @file test_gear_lighting.cpp
 * @brief Checks theme lighting casts and white-light albedo shading.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstdint>

#include <gtest/gtest.h>

#include "ui/gear_lighting.hpp"

namespace
{
    std::uint8_t red_of(ui::Color color) noexcept
    {
        return static_cast<std::uint8_t>((color >> 24) & 0xFFu);
    }

    std::uint8_t blue_of(ui::Color color) noexcept
    {
        return static_cast<std::uint8_t>((color >> 8) & 0xFFu);
    }

    std::uint8_t alpha_of(ui::Color color) noexcept
    {
        return static_cast<std::uint8_t>(color & 0xFFu);
    }
} // namespace

TEST(Small_GearLighting, NeutralThemeLeavesAnAlbedoUnchanged)
{
    const ui::ThemeLight light = ui::light_from_theme(ui::rgba(0, 0, 0), ui::rgba(255, 255, 255));
    const ui::Color albedo = ui::rgba(120, 140, 160, 200);

    EXPECT_EQ(light.key, ui::rgba(255, 255, 255));
    EXPECT_EQ(light.shadow, ui::rgba(0, 0, 0));
    EXPECT_EQ(ui::tint_albedo(albedo, light), albedo);
}

TEST(Small_GearLighting, CoolThemeCastsCoolerKeyAndShadowThanAWarmTheme)
{
    const ui::ThemeLight cool = ui::light_from_theme(ui::rgba(13, 16, 21), ui::rgba(234, 238, 243));
    const ui::ThemeLight warm = ui::light_from_theme(ui::rgba(18, 13, 12), ui::rgba(243, 234, 219));

    EXPECT_GT(blue_of(cool.key), red_of(cool.key));
    EXPECT_GT(red_of(warm.key), blue_of(warm.key));
    EXPECT_GT(blue_of(cool.shadow), red_of(cool.shadow));
    EXPECT_GT(red_of(warm.shadow), blue_of(warm.shadow));
}

TEST(Small_GearLighting, LightAndDarkThemesOfTheSameHueProduceTheSameLightDirection)
{
    const ui::ThemeLight dark = ui::light_from_theme(ui::rgba(13, 16, 21), ui::rgba(234, 238, 243));
    const ui::ThemeLight light =
        ui::light_from_theme(ui::rgba(246, 248, 250), ui::rgba(18, 24, 31));

    EXPECT_GT(blue_of(dark.key), red_of(dark.key));
    EXPECT_GT(blue_of(light.key), red_of(light.key));
}

TEST(Small_GearLighting, ShadeAlbedoBlendsFromShadowToLitAndKeepsAlpha)
{
    const ui::ThemeLight light{ui::rgba(240, 250, 255), ui::rgba(10, 14, 20)};
    const ui::Color albedo = ui::rgba(200, 180, 160, 128);

    EXPECT_EQ(ui::shade_albedo(albedo, light, 0.0f), ui::rgba(10, 14, 20, 128));
    EXPECT_EQ(ui::shade_albedo(albedo, light, 1.0f), ui::tint_albedo(albedo, light));
    EXPECT_EQ(alpha_of(ui::shade_albedo(albedo, light, 0.5f)), 128);
}

TEST(Small_GearLighting, ShadeAlbedoClampsBrightnessOutsideUnitRange)
{
    const ui::ThemeLight light{ui::rgba(255, 255, 255), ui::rgba(12, 16, 22)};
    const ui::Color albedo = ui::rgba(128, 128, 128);

    EXPECT_EQ(ui::shade_albedo(albedo, light, -0.5f), ui::rgba(12, 16, 22));
    EXPECT_EQ(ui::shade_albedo(albedo, light, 1.5f), albedo);
}

TEST(Small_GearLighting, ContrastRatioMatchesBlackAndWhiteBounds)
{
    EXPECT_DOUBLE_EQ(ui::contrast_ratio(ui::rgba(0, 0, 0), ui::rgba(0, 0, 0)), 1.0);
    EXPECT_NEAR(ui::contrast_ratio(ui::rgba(255, 255, 255), ui::rgba(0, 0, 0)), 21.0, 1e-9);
}

TEST(Small_GearLighting, ContrastInkPicksTheCandidateWithHigherContrast)
{
    const ui::Color dark = ui::rgba(13, 16, 21);
    const ui::Color light = ui::rgba(234, 238, 243);

    EXPECT_EQ(ui::contrast_ink(ui::rgba(240, 165, 0), dark, light), dark);
    EXPECT_EQ(ui::contrast_ink(ui::rgba(164, 32, 16), dark, light), light);
}
