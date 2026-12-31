/**************************************************************************/
/* canvas.hpp                                                             */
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
 * @file canvas.hpp
 * @brief Declares the drawing surface every view uses: shapes and text in design units.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

#include <imgui.h>

#include "ui/fonts.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Names which part of a text its position gives.
    enum class Align : std::uint8_t
    {
        Left,
        Centre,
        Right
    };

    /// @brief Holds how a text is set.
    struct TextStyle
    {
            FontFace face = FontFace::Regular; ///< Holds the face.
            float size = 15.5f;                ///< Holds the height, in design units.
            Color color = rgba(255, 255, 255); ///< Holds the color.
            Align align = Align::Left;         ///< Holds what the position names.
    };

    /// @brief Draws on an ImGui draw list in design units from an origin, so a view is written
    /// once for every window size. A canvas is a value: moving or scaling one makes another.
    class Canvas
    {
        public:
            /// @brief Binds a canvas to a draw list.
            /// @param origin The screen point of the canvas's (0, 0).
            /// @param scale How many pixels one unit takes.
            /// @param opacity Multiplies every color's alpha.
            Canvas(ImDrawList* draw, ImVec2 origin, float scale, float opacity = 1.0f) noexcept;

            /// @brief Returns this canvas with its origin at a point of it.
            Canvas moved(Vec2 origin) const noexcept;

            /// @brief Returns this canvas with its unit multiplied.
            Canvas scaled(float factor) const noexcept;

            /// @brief Returns this canvas with its opacity multiplied.
            Canvas faded(float opacity) const noexcept;

            /// @brief Reads the draw list.
            ImDrawList* draw() const noexcept;

            /// @brief Reads how many pixels one unit takes.
            float scale() const noexcept;

            /// @brief Reads what every color's alpha is multiplied by.
            float opacity() const noexcept;

            /// @brief Converts a point to the screen.
            ImVec2 at(Vec2 point) const noexcept;

            /// @brief Converts a screen point to this canvas.
            Vec2 from_screen(ImVec2 point) const noexcept;

            /// @brief Fills a rectangle.
            void fill(const Rect& rect, Color color, float radius = 0.0f) const;

            /// @brief Fills a rectangle with a color that changes from its top to its bottom.
            void shade(const Rect& rect, Color top, Color bottom, float radius = 0.0f) const;

            /// @brief Draws a rectangle's outline.
            void outline(const Rect& rect, Color color, float radius = 0.0f,
                         float thickness = 1.0f) const;

            /// @brief Draws a rectangle's outline as dashes.
            void dashes(const Rect& rect, Color color, float thickness = 1.5f) const;

            /// @brief Fills a disc.
            void disc(Vec2 centre, float radius, Color color) const;

            /// @brief Fills a disc with a color that changes from its top to its bottom.
            void shade_disc(Vec2 centre, float radius, Color top, Color bottom) const;

            /// @brief Draws a circle.
            void ring(Vec2 centre, float radius, Color color, float thickness = 1.0f) const;

            /// @brief Draws a part of a circle, clockwise from one angle to another.
            void arc(Vec2 centre, float radius, float from_rad, float to_rad, Color color,
                     float thickness) const;

            /// @brief Draws a line.
            void line(Vec2 from, Vec2 to, Color color, float thickness = 1.0f) const;

            /// @brief Draws connected lines.
            void lines(std::initializer_list<Vec2> points, Color color, float thickness = 1.0f,
                       bool closed = false) const;

            /// @brief Draws connected lines that turn their corners in an arc.
            /// @param corners The ends and the corners; two equal neighbours count as one.
            void rounded(const std::vector<Vec2>& corners, float radius, Color color,
                         float thickness) const;

            /// @brief Fills a convex polygon given in clockwise order.
            void polygon(std::initializer_list<Vec2> points, Color color) const;

            /// @brief Draws one line of text.
            /// @param position The point TextStyle::align names, at half the capitals' height.
            void text(Vec2 position, const std::string& text, const TextStyle& style) const;

            /// @brief Draws one line of text, cut short with an ellipsis when it is too wide.
            /// @return True when it was cut.
            bool text_within(Vec2 position, float width, const std::string& text,
                             const TextStyle& style) const;

            /// @brief Measures a text's width, in units.
            float text_width(const std::string& text, const TextStyle& style) const;

        private:
            /// @brief Converts a color to the draw list's form at this canvas's opacity.
            ImU32 paint(Color color) const noexcept;

            /// @brief Draws a filled shape and recolors its vertices from top to bottom.
            template <typename Shape>
            void shaded(float top_y, float bottom_y, Color top, Color bottom, Shape&& shape) const;

            ImDrawList* draw_;
            ImVec2 origin_;
            float scale_;
            float opacity_;
    };
} // namespace ui
