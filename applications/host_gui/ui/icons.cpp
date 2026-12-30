/**************************************************************************/
/* icons.cpp                                                              */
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
 * @file icons.cpp
 * @brief Implements the GUI's icons.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/icons.hpp"

#include <cstddef>
#include <initializer_list>
#include <iterator>

#include "ui/enum_table.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the thickness of an icon's lines.
        constexpr float K_STROKE = 2.0f;

        /// @brief Draws one icon's parts round the origin of a canvas in one color.
        class Pen
        {
            public:
                /// @brief Binds the pen to a canvas centred on the icon.
                Pen(const Canvas& canvas, Color color)
                    : canvas_(canvas), color_(color)
                {

                }

                /// @brief Draws connected lines.
                void lines(std::initializer_list<Vec2> points, bool closed = false,
                           float thickness = K_STROKE) const
                {
                    canvas_.lines(points, color_, thickness, closed);
                }

                /// @brief Draws a box from two corners.
                void box(float left, float top, float right, float bottom) const
                {
                    canvas_.outline({left, top, right - left, bottom - top}, color_, 1.5f,
                                    K_STROKE);
                }

                /// @brief Draws a dot.
                void dot(float x, float y, float radius = 1.6f) const
                {
                    canvas_.disc({x, y}, radius, color_);
                }

                /// @brief Draws a circle.
                void ring(float x, float y, float radius) const
                {
                    canvas_.ring({x, y}, radius, color_, K_STROKE);
                }

                /// @brief Draws a part of a circle.
                void arc(float x, float y, float radius, float from_rad, float to_rad) const
                {
                    canvas_.arc({x, y}, radius, from_rad, to_rad, color_, K_STROKE);
                }

                /// @brief Fills a convex shape.
                void solid(std::initializer_list<Vec2> points) const
                {
                    canvas_.polygon(points, color_);
                }

                /// @brief Draws an arrow to the right.
                void arrow(float left, float right, float y) const
                {
                    lines({{left, y}, {right, y}});
                    lines({{right - 3.5f, y - 3.5f}, {right, y}, {right - 3.5f, y + 3.5f}});
                }

            private:
                const Canvas& canvas_;
                Color color_;
        };

        /// @brief Holds one icon with what draws it.
        struct IconRow
        {
                Icon icon;                ///< Names the icon.
                void (*draw)(const Pen&); ///< Draws its lines round the origin.
        };

        /// @brief Lists the icons in the enum's order.
        constexpr IconRow K_ICONS[] = {
            {Icon::Pedal,
             [](const Pen& pen)
             {
                 pen.box(-7.0f, -11.0f, 7.0f, 11.0f);
                 pen.dot(-3.0f, -5.5f);
                 pen.dot(3.0f, -5.5f);
                 pen.dot(0.0f, 5.0f, 2.8f);
             }},
            {Icon::Amplifier,
             [](const Pen& pen)
             {
                 pen.box(-13.0f, -8.0f, 13.0f, 9.0f);
                 pen.lines({{-13.0f, 2.0f}, {13.0f, 2.0f}});
                 pen.dot(-8.0f, 5.5f, 1.3f);
                 pen.dot(-3.0f, 5.5f, 1.3f);
                 pen.dot(2.0f, 5.5f, 1.3f);
             }},
            {Icon::Cabinet,
             [](const Pen& pen)
             {
                 pen.box(-11.0f, -11.0f, 11.0f, 11.0f);
                 pen.ring(0.0f, 0.0f, 6.5f);
                 pen.dot(0.0f, 0.0f, 1.9f);
             }},
            {Icon::Rack,
             [](const Pen& pen)
             {
                 pen.box(-13.0f, -9.0f, 13.0f, -1.0f);
                 pen.box(-13.0f, 2.0f, 13.0f, 10.0f);
                 pen.dot(-8.0f, -5.0f, 1.3f);
                 pen.dot(-8.0f, 6.0f, 1.3f);
                 pen.lines({{0.0f, -5.0f}, {8.0f, -5.0f}});
                 pen.lines({{0.0f, 6.0f}, {8.0f, 6.0f}});
             }},
            {Icon::Microphone,
             [](const Pen& pen)
             {
                 pen.box(-4.0f, -11.0f, 4.0f, 2.0f);
                 pen.arc(0.0f, 0.0f, 7.5f, 0.0f, 3.1416f);
                 pen.lines({{0.0f, 7.5f}, {0.0f, 11.5f}});
                 pen.lines({{-4.0f, 11.5f}, {4.0f, 11.5f}});
             }},
            {Icon::Room,
             [](const Pen& pen)
             {
                 pen.lines({{0.0f, -11.0f}, {11.0f, -5.0f}, {11.0f, 6.0f}, {0.0f, 12.0f},
                            {-11.0f, 6.0f}, {-11.0f, -5.0f}},
                           true);
                 pen.lines({{0.0f, 1.0f}, {0.0f, -11.0f}});
                 pen.lines({{-11.0f, 6.0f}, {0.0f, 1.0f}, {11.0f, 6.0f}});
             }},
            {Icon::ChainSingle,
             [](const Pen& pen)
             {
                 pen.arrow(-11.0f, 11.0f, 0.0f);
             }},
            {Icon::ChainTwoWay,
             [](const Pen& pen)
             {
                 pen.lines({{-11.0f, 0.0f}, {-5.0f, 0.0f}});
                 pen.lines({{-1.0f, -6.0f}, {-5.0f, 0.0f}, {-1.0f, 6.0f}});
                 pen.arrow(-1.0f, 11.0f, -6.0f);
                 pen.arrow(-1.0f, 11.0f, 6.0f);
             }},
            {Icon::ChainThreeWay,
             [](const Pen& pen)
             {
                 pen.lines({{-1.0f, -9.0f}, {-5.0f, 0.0f}, {-1.0f, 9.0f}});
                 pen.arrow(-1.0f, 11.0f, -9.0f);
                 pen.arrow(-11.0f, 11.0f, 0.0f);
                 pen.arrow(-1.0f, 11.0f, 9.0f);
             }},
            {Icon::ChainParallel,
             [](const Pen& pen)
             {
                 pen.arrow(-11.0f, 11.0f, -5.5f);
                 pen.arrow(-11.0f, 11.0f, 5.5f);
             }},
            {Icon::Mixer,
             [](const Pen& pen)
             {
                 pen.lines({{-7.0f, -10.0f}, {-7.0f, 10.0f}});
                 pen.lines({{0.0f, -10.0f}, {0.0f, 10.0f}});
                 pen.lines({{7.0f, -10.0f}, {7.0f, 10.0f}});
                 pen.lines({{-10.0f, -3.0f}, {-4.0f, -3.0f}}, false, 4.0f);
                 pen.lines({{-3.0f, 4.0f}, {3.0f, 4.0f}}, false, 4.0f);
                 pen.lines({{4.0f, -1.0f}, {10.0f, -1.0f}}, false, 4.0f);
             }},
            {Icon::Tuner,
             [](const Pen& pen)
             {
                 pen.lines({{-4.0f, -10.0f}, {-4.0f, -2.0f}});
                 pen.lines({{4.0f, -10.0f}, {4.0f, -2.0f}});
                 pen.arc(0.0f, -2.0f, 4.0f, 0.0f, 3.1416f);
                 pen.lines({{0.0f, 2.0f}, {0.0f, 11.0f}});
                 pen.lines({{-9.0f, -8.0f}, {-9.0f, -3.0f}});
                 pen.lines({{9.0f, -8.0f}, {9.0f, -3.0f}});
             }},
            {Icon::Power,
             [](const Pen& pen)
             {
                 pen.lines({{0.0f, -9.0f}, {0.0f, -1.0f}});
                 pen.arc(0.0f, 1.0f, 7.5f, -0.85f, 3.99f);
             }},
            {Icon::Up,
             [](const Pen& pen)
             {
                 pen.lines({{-4.0f, 2.0f}, {0.0f, -2.0f}, {4.0f, 2.0f}});
             }},
            {Icon::Down,
             [](const Pen& pen)
             {
                 pen.lines({{-4.0f, -2.0f}, {0.0f, 2.0f}, {4.0f, -2.0f}});
             }},
            {Icon::Save,
             [](const Pen& pen)
             {
                 pen.lines({{-9.0f, 1.0f}, {-9.0f, 9.0f}, {9.0f, 9.0f}, {9.0f, 1.0f}});
                 pen.lines({{0.0f, -10.0f}, {0.0f, 3.0f}});
                 pen.lines({{-4.0f, -1.0f}, {0.0f, 3.0f}, {4.0f, -1.0f}});
             }},
            {Icon::Folder,
             [](const Pen& pen)
             {
                 pen.lines({{-10.0f, 8.0f}, {-10.0f, -7.0f}, {-3.0f, -7.0f}, {-1.0f, -4.0f},
                            {10.0f, -4.0f}, {10.0f, 8.0f}},
                           true);
             }},
            {Icon::Settings,
             [](const Pen& pen)
             {
                 pen.lines({{-9.0f, -6.0f}, {9.0f, -6.0f}});
                 pen.lines({{-9.0f, 0.0f}, {9.0f, 0.0f}});
                 pen.lines({{-9.0f, 6.0f}, {9.0f, 6.0f}});
                 pen.dot(4.0f, -6.0f, 2.8f);
                 pen.dot(-4.0f, 0.0f, 2.8f);
                 pen.dot(2.0f, 6.0f, 2.8f);
             }},
            {Icon::Tracks,
             [](const Pen& pen)
             {
                 pen.lines({{-10.0f, -6.0f}, {2.0f, -6.0f}}, false, 3.6f);
                 pen.lines({{-4.0f, 0.0f}, {10.0f, 0.0f}}, false, 3.6f);
                 pen.lines({{-10.0f, 6.0f}, {-1.0f, 6.0f}}, false, 3.6f);
             }},
            {Icon::Search,
             [](const Pen& pen)
             {
                 pen.ring(-2.0f, -2.0f, 6.0f);
                 pen.lines({{2.6f, 2.6f}, {8.0f, 8.0f}});
             }},
            {Icon::Close,
             [](const Pen& pen)
             {
                 pen.lines({{-5.0f, -5.0f}, {5.0f, 5.0f}});
                 pen.lines({{5.0f, -5.0f}, {-5.0f, 5.0f}});
             }},
            {Icon::Plus,
             [](const Pen& pen)
             {
                 pen.lines({{-7.0f, 0.0f}, {7.0f, 0.0f}});
                 pen.lines({{0.0f, -7.0f}, {0.0f, 7.0f}});
             }},
            {Icon::Record,
             [](const Pen& pen)
             {
                 pen.dot(0.0f, 0.0f, 7.5f);
             }},
            {Icon::Play,
             [](const Pen& pen)
             {
                 pen.solid({{-5.5f, -8.5f}, {8.5f, 0.0f}, {-5.5f, 8.5f}});
             }},
            {Icon::Stop,
             [](const Pen& pen)
             {
                 pen.solid({{-6.5f, -6.5f}, {6.5f, -6.5f}, {6.5f, 6.5f}, {-6.5f, 6.5f}});
             }},
            {Icon::Rewind,
             [](const Pen& pen)
             {
                 pen.solid({{8.0f, -7.5f}, {8.0f, 7.5f}, {-4.0f, 0.0f}});
                 pen.solid({{-8.0f, -7.5f}, {-5.0f, -7.5f}, {-5.0f, 7.5f}, {-8.0f, 7.5f}});
             }},
            {Icon::Loop,
             [](const Pen& pen)
             {
                 pen.lines({{-9.0f, 1.0f}, {-9.0f, -4.5f}, {8.0f, -4.5f}});
                 pen.lines({{5.0f, -8.0f}, {8.5f, -4.5f}, {5.0f, -1.0f}});
                 pen.lines({{9.0f, -1.0f}, {9.0f, 4.5f}, {-8.0f, 4.5f}});
                 pen.lines({{-5.0f, 8.0f}, {-8.5f, 4.5f}, {-5.0f, 1.0f}});
             }},
            {Icon::Metronome,
             [](const Pen& pen)
             {
                 pen.lines({{-7.5f, 10.0f}, {-3.0f, -10.0f}, {3.0f, -10.0f}, {7.5f, 10.0f}}, true);
                 pen.lines({{0.0f, 4.0f}, {8.0f, -8.0f}});
             }},
            {Icon::Speaker,
             [](const Pen& pen)
             {
                 pen.solid({{-9.0f, -4.0f}, {-4.0f, -4.0f}, {-4.0f, 4.0f}, {-9.0f, 4.0f}});
                 pen.solid({{-4.5f, -4.0f}, {2.0f, -9.0f}, {2.0f, 9.0f}, {-4.5f, 4.0f}});
                 pen.arc(1.0f, 0.0f, 7.0f, -0.8f, 0.8f);
             }},
            {Icon::Undo,
             [](const Pen& pen)
             {
                 pen.lines({{-4.0f, -9.0f}, {-9.0f, -4.0f}, {-4.0f, 1.0f}});
                 pen.lines({{-9.0f, -4.0f}, {4.0f, -4.0f}});
                 pen.arc(4.0f, 2.0f, 6.0f, -1.5708f, 1.5708f);
             }},
            {Icon::Redo,
             [](const Pen& pen)
             {
                 pen.lines({{4.0f, -9.0f}, {9.0f, -4.0f}, {4.0f, 1.0f}});
                 pen.lines({{9.0f, -4.0f}, {-4.0f, -4.0f}});
                 pen.arc(-4.0f, 2.0f, 6.0f, 1.5708f, 4.7124f);
             }},
            {Icon::Capture,
             [](const Pen& pen)
             {
                 pen.lines({{-10.0f, -5.0f}, {-10.0f, -10.0f}, {-5.0f, -10.0f}});
                 pen.lines({{5.0f, -10.0f}, {10.0f, -10.0f}, {10.0f, -5.0f}});
                 pen.lines({{10.0f, 5.0f}, {10.0f, 10.0f}, {5.0f, 10.0f}});
                 pen.lines({{-5.0f, 10.0f}, {-10.0f, 10.0f}, {-10.0f, 5.0f}});
                 pen.dot(0.0f, 0.0f, 4.0f);
             }},
            {Icon::Look,
             [](const Pen& pen)
             {
                 pen.ring(0.0f, 0.0f, 8.5f);
                 pen.solid({{0.0f, -8.5f}, {4.25f, -7.36f}, {7.36f, -4.25f}, {8.5f, 0.0f},
                            {7.36f, 4.25f}, {4.25f, 7.36f}, {0.0f, 8.5f}});
             }},
        };

        static_assert(is_in_enum_order(K_ICONS, &IconRow::icon) &&
                          std::size(K_ICONS) == K_ICON_COUNT,
                      "every icon has one row, in the enum's order");
    } // namespace

    void draw_icon(const Canvas& canvas, Icon icon, Vec2 centre, Color color)
    {
        const Canvas at_centre = canvas.moved(centre);
        const Pen pen(at_centre, color);
        K_ICONS[static_cast<std::size_t>(icon)].draw(pen);
    }
} // namespace ui
