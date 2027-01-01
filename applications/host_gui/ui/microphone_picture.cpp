/**************************************************************************/
/* microphone_picture.cpp                                                 */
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
 * @file microphone_picture.cpp
 * @brief Implements the pictures of the shipped microphones.
 * @author Mustafa Garip
 */

#include "ui/microphone_picture.hpp"

#include <algorithm>
#include <cstddef>
#include <iterator>

#include "ui/enum_table.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the box every microphone is drawn in, in its own units.
        constexpr Vec2 K_BOX{100.0f, 120.0f};

        /// @brief Holds white-light material albedos; lighting comes from theme_light().
        constexpr Color K_BLACK = rgba(58, 58, 60);
        constexpr Color K_GRAPHITE = rgba(98, 98, 102);
        constexpr Color K_STEEL = rgba(188, 188, 192);
        constexpr Color K_BRONZE = rgba(124, 106, 78);

        using SushiDSP::room::MicrophoneKind;

        /// @brief Draws a round part seen from its side: darker at its edges, a light along it.
        void draw_barrel(const Canvas& canvas, const Rect& rect, Color albedo, float radius,
                         const ThemeLight& lighting)
        {
            const Color color = tint_albedo(albedo, lighting);
            const Color shadow = mix(color, lighting.shadow, 0.4f);
            const Color light = mix(color, lighting.key, 0.28f);
            canvas.fill(rect, shadow, radius);
            canvas.fill({rect.x + 0.1f * rect.w, rect.y, 0.72f * rect.w, rect.h}, color, radius);
            canvas.fill({rect.x + 0.24f * rect.w, rect.y + 1.0f, 0.14f * rect.w, rect.h - 2.0f},
                        light, radius);
        }

        /// @brief Draws a round body that narrows from its top to its foot.
        void draw_taper(const Canvas& canvas, const Rect& rect, float foot, Color albedo,
                        const ThemeLight& lighting)
        {
            const Color color = tint_albedo(albedo, lighting);
            const float in = 0.5f * (rect.w - foot);
            const float right = rect.x + rect.w;
            const float low = rect.y + rect.h;
            canvas.polygon({{rect.x, rect.y}, {right, rect.y}, {right - in, low},
                            {rect.x + in, low}},
                           mix(color, lighting.shadow, 0.4f));
            canvas.polygon({{rect.x + 0.1f * rect.w, rect.y}, {right - 0.16f * rect.w, rect.y},
                            {right - in - 0.16f * foot, low}, {rect.x + in + 0.1f * foot, low}},
                           color);
            canvas.polygon({{rect.x + 0.24f * rect.w, rect.y}, {rect.x + 0.38f * rect.w, rect.y},
                            {rect.x + in + 0.38f * foot, low}, {rect.x + in + 0.24f * foot, low}},
                           mix(color, lighting.key, 0.22f));
        }

        /// @brief Draws the wires of a grille over a rectangle.
        /// @param step The distance between two wires; a value of 0 leaves that direction out.
        void draw_mesh(const Canvas& canvas, const Rect& rect, Vec2 step, Color albedo,
                       const ThemeLight& lighting)
        {
            const Color color = tint_albedo(albedo, lighting);
            for (float x = rect.x + step.x; step.x > 0.0f && x < rect.x + rect.w; x += step.x)
            {
                canvas.line({x, rect.y}, {x, rect.y + rect.h}, color);
            }
            for (float y = rect.y + step.y; step.y > 0.0f && y < rect.y + rect.h; y += step.y)
            {
                canvas.line({rect.x, y}, {rect.x + rect.w, y}, color);
            }
        }

        /// @brief Draws a slim pencil with slots round its capsule.
        void draw_condenser(const Canvas& canvas, const ThemeLight& lighting)
        {
            const Color black = tint_albedo(K_BLACK, lighting);
            draw_barrel(canvas, {38.0f, 8.0f, 24.0f, 26.0f}, K_STEEL, 4.0f, lighting);
            canvas.fill({40.0f, 13.0f, 20.0f, 4.0f}, black, 1.0f);
            canvas.fill({40.0f, 20.0f, 20.0f, 4.0f}, black, 1.0f);
            canvas.fill({40.0f, 27.0f, 20.0f, 4.0f}, black, 1.0f);
            draw_barrel(canvas, {36.5f, 34.0f, 27.0f, 76.0f}, K_STEEL, 2.0f, lighting);
            canvas.line({37.0f, 40.0f}, {63.0f, 40.0f}, tint_albedo(K_GRAPHITE, lighting));
            draw_barrel(canvas, {40.0f, 110.0f, 20.0f, 7.0f}, K_GRAPHITE, 1.0f, lighting);
        }

        /// @brief Draws a flat-topped head over a ring and a body that narrows.
        void draw_ms57(const Canvas& canvas, const ThemeLight& lighting)
        {
            const Color steel = tint_albedo(K_STEEL, lighting);
            draw_barrel(canvas, {35.0f, 6.0f, 30.0f, 27.0f}, K_GRAPHITE, 3.0f, lighting);
            draw_mesh(canvas, {36.0f, 11.0f, 28.0f, 21.0f}, {4.0f, 0.0f}, K_BLACK, lighting);
            canvas.fill({34.0f, 5.0f, 32.0f, 5.0f}, steel, 2.0f);
            draw_barrel(canvas, {31.0f, 33.0f, 38.0f, 10.0f}, K_BLACK, 2.0f, lighting);
            draw_taper(canvas, {32.0f, 43.0f, 36.0f, 58.0f}, 23.0f, K_GRAPHITE, lighting);
            canvas.fill({38.0f, 56.0f, 22.0f, 5.0f}, steel, 1.0f);
            draw_barrel(canvas, {39.0f, 101.0f, 22.0f, 16.0f}, K_BLACK, 1.0f, lighting);
        }

        /// @brief Draws a long square head that runs into a heavy body with a ring at its foot.
        void draw_dm421(const Canvas& canvas, const ThemeLight& lighting)
        {
            draw_barrel(canvas, {27.0f, 4.0f, 46.0f, 50.0f}, K_BLACK, 9.0f, lighting);
            draw_mesh(canvas, {31.0f, 10.0f, 38.0f, 40.0f}, {6.0f, 5.0f}, K_GRAPHITE, lighting);
            draw_taper(canvas, {27.0f, 54.0f, 46.0f, 46.0f}, 34.0f, K_BLACK, lighting);
            canvas.line({29.0f, 58.0f}, {71.0f, 58.0f}, tint_albedo(K_STEEL, lighting), 1.5f);
            draw_barrel(canvas, {33.0f, 100.0f, 34.0f, 9.0f}, K_GRAPHITE, 2.0f, lighting);
            draw_barrel(canvas, {39.0f, 109.0f, 22.0f, 8.0f}, K_BLACK, 1.0f, lighting);
        }

        /// @brief Draws a flat body with a wide grille on its face.
        void draw_e960(const Canvas& canvas, const ThemeLight& lighting)
        {
            const Color steel = tint_albedo(K_STEEL, lighting);
            canvas.shade({25.0f, 6.0f, 50.0f, 82.0f}, tint_albedo(K_GRAPHITE, lighting),
                         tint_albedo(K_BLACK, lighting), 13.0f);
            canvas.shade({31.0f, 12.0f, 38.0f, 48.0f}, steel,
                         tint_albedo(rgba(120, 120, 124), lighting), 8.0f);
            draw_mesh(canvas, {33.0f, 14.0f, 34.0f, 44.0f}, {4.0f, 4.0f}, K_GRAPHITE, lighting);
            canvas.fill({38.0f, 70.0f, 24.0f, 4.0f}, steel, 1.0f);
            draw_taper(canvas, {37.0f, 88.0f, 26.0f, 16.0f}, 20.0f, K_BLACK, lighting);
            draw_barrel(canvas, {40.0f, 104.0f, 20.0f, 13.0f}, K_STEEL, 1.0f, lighting);
        }

        /// @brief Draws a broad slotted head held by a yoke on a thin stem.
        void draw_ribbon(const Canvas& canvas, const ThemeLight& lighting)
        {
            const Color graphite = tint_albedo(K_GRAPHITE, lighting);
            canvas.lines({{21.0f, 40.0f}, {21.0f, 84.0f}, {79.0f, 84.0f}, {79.0f, 40.0f}},
                         tint_albedo(K_STEEL, lighting), 4.0f);
            draw_barrel(canvas, {28.0f, 4.0f, 44.0f, 58.0f}, K_BRONZE, 10.0f, lighting);
            canvas.fill({33.0f, 11.0f, 34.0f, 44.0f}, tint_albedo(K_BLACK, lighting), 5.0f);
            draw_mesh(canvas, {33.0f, 13.0f, 34.0f, 40.0f}, {5.0f, 0.0f}, K_BRONZE, lighting);
            draw_barrel(canvas, {34.0f, 62.0f, 32.0f, 16.0f}, K_BRONZE, 3.0f, lighting);
            canvas.disc({21.0f, 40.0f}, 5.0f, graphite);
            canvas.disc({79.0f, 40.0f}, 5.0f, graphite);
            draw_barrel(canvas, {44.0f, 84.0f, 12.0f, 33.0f}, K_STEEL, 1.0f, lighting);
        }

        /// @brief Holds the draught of one microphone.
        struct MicrophonePicture
        {
                MicrophoneKind kind;                                           ///< Names the mic.
                void (*draw)(const Canvas& canvas, const ThemeLight& lighting); ///< Draws it.
        };

        /// @brief Lists the pictures in MicrophoneKind order.
        constexpr MicrophonePicture K_PICTURES[] = {
            {MicrophoneKind::FlatCondenser, draw_condenser},
            {MicrophoneKind::Ms57, draw_ms57},
            {MicrophoneKind::Dm421, draw_dm421},
            {MicrophoneKind::E960, draw_e960},
            {MicrophoneKind::Ribbon4083, draw_ribbon},
        };

        static_assert(is_in_enum_order(K_PICTURES, &MicrophonePicture::kind) &&
                          std::size(K_PICTURES) == SushiDSP::room::K_MICROPHONE_KIND_COUNT,
                      "every microphone has one picture, in the enum's order");
    } // namespace

    void draw_microphone_picture(const Canvas& canvas, const Rect& rect,
                                 SushiDSP::room::MicrophoneKind kind)
    {
        constexpr float K_MARGIN = 3.0f;
        const float scale = std::min((rect.w - 2.0f * K_MARGIN) / K_BOX.x,
                                     (rect.h - 2.0f * K_MARGIN) / K_BOX.y);
        const Vec2 middle = rect.centre();
        const Canvas box = canvas
                               .moved({middle.x - 0.5f * scale * K_BOX.x,
                                       middle.y - 0.5f * scale * K_BOX.y})
                               .scaled(scale);
        K_PICTURES[static_cast<std::size_t>(kind)].draw(box, theme_light());
    }
} // namespace ui
