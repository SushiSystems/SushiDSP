/**************************************************************************/
/* gear_lighting.cpp                                                      */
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
 * @file gear_lighting.cpp
 * @brief Implements theme-derived lighting casts for neutral gear albedos.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/gear_lighting.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ui
{
    namespace
    {
        /// @brief Returns the 0..255 value of one packed colour channel.
        std::uint8_t channel_of(Color color, int shift) noexcept
        {
            return static_cast<std::uint8_t>((color >> shift) & 0xFFu);
        }

        /// @brief Scales RGB so the brightest channel reaches 255, keeping the colour temperature.
        Color normalize_peak(Color color) noexcept
        {
            const std::uint8_t r = channel_of(color, 24);
            const std::uint8_t g = channel_of(color, 16);
            const std::uint8_t b = channel_of(color, 8);
            const std::uint8_t peak = std::max({r, g, b});
            if (peak == 0)
            {
                return rgba(255, 255, 255);
            }
            const float scale = 255.0f / static_cast<float>(peak);
            return rgba(static_cast<std::uint8_t>(std::lround(static_cast<float>(r) * scale)),
                        static_cast<std::uint8_t>(std::lround(static_cast<float>(g) * scale)),
                        static_cast<std::uint8_t>(std::lround(static_cast<float>(b) * scale)));
        }
    } // namespace

    double relative_luminance(Color color) noexcept
    {
        const auto linear = [color](int shift)
        {
            const double value = static_cast<double>(channel_of(color, shift)) / 255.0;
            return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
        };
        return 0.2126 * linear(24) + 0.7152 * linear(16) + 0.0722 * linear(8);
    }

    double contrast_ratio(Color first, Color second) noexcept
    {
        const double a = relative_luminance(first);
        const double b = relative_luminance(second);
        return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
    }

    Color contrast_ink(Color face, Color dark, Color light) noexcept
    {
        return contrast_ratio(face, dark) >= contrast_ratio(face, light) ? dark : light;
    }

    ThemeLight light_from_theme(Color background, Color ink) noexcept
    {
        const bool background_brighter = relative_luminance(background) >= relative_luminance(ink);
        const Color bright = background_brighter ? background : ink;
        const Color deep = background_brighter ? ink : background;
        return ThemeLight{normalize_peak(mix(rgba(255, 255, 255), bright, 0.85f)),
                          mix(rgba(0, 0, 0), deep, 0.70f)};
    }

    Color tint_albedo(Color albedo, const ThemeLight& light) noexcept
    {
        const auto multiply = [](std::uint8_t first, std::uint8_t second)
        {
            return static_cast<std::uint8_t>(
                (static_cast<std::uint32_t>(first) * static_cast<std::uint32_t>(second) + 127u) /
                255u);
        };
        return rgba(multiply(channel_of(albedo, 24), channel_of(light.key, 24)),
                    multiply(channel_of(albedo, 16), channel_of(light.key, 16)),
                    multiply(channel_of(albedo, 8), channel_of(light.key, 8)),
                    channel_of(albedo, 0));
    }

    Color shade_albedo(Color albedo, const ThemeLight& light, float brightness) noexcept
    {
        const float amount = std::clamp(brightness, 0.0f, 1.0f);
        const Color lit = tint_albedo(albedo, light);
        const Color shadow = (light.shadow & 0xFFFFFF00u) | (albedo & 0xFFu);
        return mix(shadow, lit, amount);
    }
} // namespace ui
