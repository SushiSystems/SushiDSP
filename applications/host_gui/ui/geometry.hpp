/**************************************************************************/
/* geometry.hpp                                                           */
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
 * @file geometry.hpp
 * @brief The view layer's plain geometry and color types, free of ImGui and OpenGL.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>

namespace ui
{
    /// @brief A rack slot's stable identity. It lives here, in the layer that owns no ImGui and no
    /// rig, so a unit that only does arithmetic on slot ids never has to reach up to the
    /// controller for the type. RigController::SlotId is an alias of this.
    using SlotId = std::uint32_t;

    /// @brief A point or a size, in panel-local units.
    struct Vec2
    {
            float x;
            float y;
    };

    /// @brief A rectangle by its top-left corner and its size, in design units.
    struct Rect
    {
            float x; ///< Holds the left edge.
            float y; ///< Holds the top edge.
            float w; ///< Holds the width.
            float h; ///< Holds the height.

            /// @brief Returns the centre.
            constexpr Vec2 centre() const noexcept
            {
                return Vec2{x + 0.5f * w, y + 0.5f * h};
            }

            /// @brief Returns the rectangle with every edge moved inward; a negative margin grows
            /// it.
            constexpr Rect inset(float margin) const noexcept
            {
                return Rect{x + margin, y + margin, w - 2.0f * margin, h - 2.0f * margin};
            }

            /// @brief Reports whether a point is inside.
            constexpr bool holds(Vec2 point) const noexcept
            {
                return point.x >= x && point.x <= x + w && point.y >= y && point.y <= y + h;
            }
    };

    /// @brief Returns the rectangle of a size round a centre.
    constexpr Rect rect_around(Vec2 centre, Vec2 size) noexcept
    {
        return Rect{centre.x - 0.5f * size.x, centre.y - 0.5f * size.y, size.x, size.y};
    }

    /// @brief A color packed as 0xRRGGBBAA.
    using Color = std::uint32_t;

    /// @brief Packs four 8-bit channels into a Color.
    /// @param r Red.
    /// @param g Green.
    /// @param b Blue.
    /// @param a Alpha; opaque by default.
    /// @return The packed color.
    constexpr Color rgba(std::uint8_t r, std::uint8_t g, std::uint8_t b, std::uint8_t a = 255)
    {
        return (static_cast<Color>(r) << 24) | (static_cast<Color>(g) << 16) |
               (static_cast<Color>(b) << 8) | static_cast<Color>(a);
    }

    /// @brief Returns a color with its alpha multiplied.
    /// @param opacity From 0 to 1.
    constexpr Color with_opacity(Color color, float opacity) noexcept
    {
        const float alpha = static_cast<float>(color & 0xFFu) * opacity;
        return (color & 0xFFFFFF00u) | static_cast<Color>(alpha + 0.5f);
    }

    /// @brief Returns the color a fraction of the way from one to another, channel by channel.
    /// @param fraction From 0, the first color, to 1, the second.
    constexpr Color mix(Color from, Color to, float fraction) noexcept
    {
        Color result = 0;
        for (int shift = 0; shift < 32; shift += 8)
        {
            const float a = static_cast<float>((from >> shift) & 0xFFu);
            const float b = static_cast<float>((to >> shift) & 0xFFu);
            result |= static_cast<Color>(a + (b - a) * fraction + 0.5f) << shift;
        }
        return result;
    }
} // namespace ui
