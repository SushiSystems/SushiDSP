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

#include <initializer_list>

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

        /// @brief Draws the gear icons.
        void draw_gear_icon(const Pen& pen, Icon icon)
        {
            switch (icon)
            {
            case Icon::Pedal:
                pen.box(-7.0f, -11.0f, 7.0f, 11.0f);
                pen.dot(-3.0f, -5.5f);
                pen.dot(3.0f, -5.5f);
                pen.dot(0.0f, 5.0f, 2.8f);
                break;
            case Icon::Amplifier:
                pen.box(-13.0f, -8.0f, 13.0f, 9.0f);
                pen.lines({{-13.0f, 2.0f}, {13.0f, 2.0f}});
                pen.dot(-8.0f, 5.5f, 1.3f);
                pen.dot(-3.0f, 5.5f, 1.3f);
                pen.dot(2.0f, 5.5f, 1.3f);
                break;
            case Icon::Cabinet:
                pen.box(-11.0f, -11.0f, 11.0f, 11.0f);
                pen.ring(0.0f, 0.0f, 6.5f);
                pen.dot(0.0f, 0.0f, 1.9f);
                break;
            case Icon::Rack:
                pen.box(-13.0f, -9.0f, 13.0f, -1.0f);
                pen.box(-13.0f, 2.0f, 13.0f, 10.0f);
                pen.dot(-8.0f, -5.0f, 1.3f);
                pen.dot(-8.0f, 6.0f, 1.3f);
                pen.lines({{0.0f, -5.0f}, {8.0f, -5.0f}});
                pen.lines({{0.0f, 6.0f}, {8.0f, 6.0f}});
                break;
            case Icon::Microphone:
                pen.box(-4.0f, -11.0f, 4.0f, 2.0f);
                pen.arc(0.0f, 0.0f, 7.5f, 0.0f, 3.1416f);
                pen.lines({{0.0f, 7.5f}, {0.0f, 11.5f}});
                pen.lines({{-4.0f, 11.5f}, {4.0f, 11.5f}});
                break;
            case Icon::Room:
                pen.lines({{0.0f, -11.0f}, {11.0f, -5.0f}, {11.0f, 6.0f}, {0.0f, 12.0f},
                           {-11.0f, 6.0f}, {-11.0f, -5.0f}},
                          true);
                pen.lines({{0.0f, 1.0f}, {0.0f, -11.0f}});
                pen.lines({{-11.0f, 6.0f}, {0.0f, 1.0f}, {11.0f, 6.0f}});
                break;
            case Icon::Speaker:
                pen.solid({{-9.0f, -4.0f}, {-4.0f, -4.0f}, {-4.0f, 4.0f}, {-9.0f, 4.0f}});
                pen.solid({{-4.5f, -4.0f}, {2.0f, -9.0f}, {2.0f, 9.0f}, {-4.5f, 4.0f}});
                pen.arc(1.0f, 0.0f, 7.0f, -0.8f, 0.8f);
                break;
            default:
                break;
            }
        }

        /// @brief Draws the chain icons.
        void draw_chain_icon(const Pen& pen, Icon icon)
        {
            switch (icon)
            {
            case Icon::ChainSingle:
                pen.arrow(-11.0f, 11.0f, 0.0f);
                break;
            case Icon::ChainTwoWay:
                pen.lines({{-11.0f, 0.0f}, {-5.0f, 0.0f}});
                pen.lines({{-1.0f, -6.0f}, {-5.0f, 0.0f}, {-1.0f, 6.0f}});
                pen.arrow(-1.0f, 11.0f, -6.0f);
                pen.arrow(-1.0f, 11.0f, 6.0f);
                break;
            case Icon::ChainThreeWay:
                pen.lines({{-1.0f, -9.0f}, {-5.0f, 0.0f}, {-1.0f, 9.0f}});
                pen.arrow(-1.0f, 11.0f, -9.0f);
                pen.arrow(-11.0f, 11.0f, 0.0f);
                pen.arrow(-1.0f, 11.0f, 9.0f);
                break;
            case Icon::ChainParallel:
                pen.arrow(-11.0f, 11.0f, -5.5f);
                pen.arrow(-11.0f, 11.0f, 5.5f);
                break;
            default:
                break;
            }
        }

        /// @brief Draws the transport icons.
        void draw_transport_icon(const Pen& pen, Icon icon)
        {
            switch (icon)
            {
            case Icon::Record:
                pen.dot(0.0f, 0.0f, 7.5f);
                break;
            case Icon::Play:
                pen.solid({{-5.5f, -8.5f}, {8.5f, 0.0f}, {-5.5f, 8.5f}});
                break;
            case Icon::Stop:
                pen.solid({{-6.5f, -6.5f}, {6.5f, -6.5f}, {6.5f, 6.5f}, {-6.5f, 6.5f}});
                break;
            case Icon::Rewind:
                pen.solid({{8.0f, -7.5f}, {8.0f, 7.5f}, {-4.0f, 0.0f}});
                pen.solid({{-8.0f, -7.5f}, {-5.0f, -7.5f}, {-5.0f, 7.5f}, {-8.0f, 7.5f}});
                break;
            case Icon::Loop:
                pen.lines({{-9.0f, 1.0f}, {-9.0f, -4.5f}, {8.0f, -4.5f}});
                pen.lines({{5.0f, -8.0f}, {8.5f, -4.5f}, {5.0f, -1.0f}});
                pen.lines({{9.0f, -1.0f}, {9.0f, 4.5f}, {-8.0f, 4.5f}});
                pen.lines({{-5.0f, 8.0f}, {-8.5f, 4.5f}, {-5.0f, 1.0f}});
                break;
            case Icon::Metronome:
                pen.lines({{-7.5f, 10.0f}, {-3.0f, -10.0f}, {3.0f, -10.0f}, {7.5f, 10.0f}}, true);
                pen.lines({{0.0f, 4.0f}, {8.0f, -8.0f}});
                break;
            default:
                break;
            }
        }

        /// @brief Draws the icons of the bars and the lists.
        void draw_control_icon(const Pen& pen, Icon icon)
        {
            switch (icon)
            {
            case Icon::Mixer:
                pen.lines({{-7.0f, -10.0f}, {-7.0f, 10.0f}});
                pen.lines({{0.0f, -10.0f}, {0.0f, 10.0f}});
                pen.lines({{7.0f, -10.0f}, {7.0f, 10.0f}});
                pen.lines({{-10.0f, -3.0f}, {-4.0f, -3.0f}}, false, 4.0f);
                pen.lines({{-3.0f, 4.0f}, {3.0f, 4.0f}}, false, 4.0f);
                pen.lines({{4.0f, -1.0f}, {10.0f, -1.0f}}, false, 4.0f);
                break;
            case Icon::Tuner:
                pen.lines({{-4.0f, -10.0f}, {-4.0f, -2.0f}});
                pen.lines({{4.0f, -10.0f}, {4.0f, -2.0f}});
                pen.arc(0.0f, -2.0f, 4.0f, 0.0f, 3.1416f);
                pen.lines({{0.0f, 2.0f}, {0.0f, 11.0f}});
                pen.lines({{-9.0f, -8.0f}, {-9.0f, -3.0f}});
                pen.lines({{9.0f, -8.0f}, {9.0f, -3.0f}});
                break;
            case Icon::Power:
                pen.lines({{0.0f, -9.0f}, {0.0f, -1.0f}});
                pen.arc(0.0f, 1.0f, 7.5f, -0.85f, 3.99f);
                break;
            case Icon::Up:
                pen.lines({{-4.0f, 2.0f}, {0.0f, -2.0f}, {4.0f, 2.0f}});
                break;
            case Icon::Down:
                pen.lines({{-4.0f, -2.0f}, {0.0f, 2.0f}, {4.0f, -2.0f}});
                break;
            case Icon::Save:
                pen.lines({{-9.0f, 1.0f}, {-9.0f, 9.0f}, {9.0f, 9.0f}, {9.0f, 1.0f}});
                pen.lines({{0.0f, -10.0f}, {0.0f, 3.0f}});
                pen.lines({{-4.0f, -1.0f}, {0.0f, 3.0f}, {4.0f, -1.0f}});
                break;
            case Icon::Folder:
                pen.lines({{-10.0f, 8.0f}, {-10.0f, -7.0f}, {-3.0f, -7.0f}, {-1.0f, -4.0f},
                           {10.0f, -4.0f}, {10.0f, 8.0f}},
                          true);
                break;
            case Icon::Settings:
                pen.lines({{-9.0f, -6.0f}, {9.0f, -6.0f}});
                pen.lines({{-9.0f, 0.0f}, {9.0f, 0.0f}});
                pen.lines({{-9.0f, 6.0f}, {9.0f, 6.0f}});
                pen.dot(4.0f, -6.0f, 2.8f);
                pen.dot(-4.0f, 0.0f, 2.8f);
                pen.dot(2.0f, 6.0f, 2.8f);
                break;
            case Icon::Tracks:
                pen.lines({{-10.0f, -6.0f}, {2.0f, -6.0f}}, false, 3.6f);
                pen.lines({{-4.0f, 0.0f}, {10.0f, 0.0f}}, false, 3.6f);
                pen.lines({{-10.0f, 6.0f}, {-1.0f, 6.0f}}, false, 3.6f);
                break;
            case Icon::Search:
                pen.ring(-2.0f, -2.0f, 6.0f);
                pen.lines({{2.6f, 2.6f}, {8.0f, 8.0f}});
                break;
            case Icon::Close:
                pen.lines({{-5.0f, -5.0f}, {5.0f, 5.0f}});
                pen.lines({{5.0f, -5.0f}, {-5.0f, 5.0f}});
                break;
            case Icon::Plus:
                pen.lines({{-7.0f, 0.0f}, {7.0f, 0.0f}});
                pen.lines({{0.0f, -7.0f}, {0.0f, 7.0f}});
                break;
            case Icon::Undo:
                pen.lines({{-4.0f, -9.0f}, {-9.0f, -4.0f}, {-4.0f, 1.0f}});
                pen.lines({{-9.0f, -4.0f}, {4.0f, -4.0f}});
                pen.arc(4.0f, 2.0f, 6.0f, -1.5708f, 1.5708f);
                break;
            case Icon::Redo:
                pen.lines({{4.0f, -9.0f}, {9.0f, -4.0f}, {4.0f, 1.0f}});
                pen.lines({{9.0f, -4.0f}, {-4.0f, -4.0f}});
                pen.arc(-4.0f, 2.0f, 6.0f, 1.5708f, 4.7124f);
                break;
            case Icon::Capture:
                pen.lines({{-10.0f, -5.0f}, {-10.0f, -10.0f}, {-5.0f, -10.0f}});
                pen.lines({{5.0f, -10.0f}, {10.0f, -10.0f}, {10.0f, -5.0f}});
                pen.lines({{10.0f, 5.0f}, {10.0f, 10.0f}, {5.0f, 10.0f}});
                pen.lines({{-5.0f, 10.0f}, {-10.0f, 10.0f}, {-10.0f, 5.0f}});
                pen.dot(0.0f, 0.0f, 4.0f);
                break;
            default:
                break;
            }
        }
    } // namespace

    void draw_icon(const Canvas& canvas, Icon icon, Vec2 centre, Color color)
    {
        const Canvas at_centre = canvas.moved(centre);
        const Pen pen(at_centre, color);
        draw_gear_icon(pen, icon);
        draw_chain_icon(pen, icon);
        draw_transport_icon(pen, icon);
        draw_control_icon(pen, icon);
    }
} // namespace ui
