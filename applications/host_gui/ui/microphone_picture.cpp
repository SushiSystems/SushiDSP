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

namespace ui
{
    namespace
    {
        /// @brief Holds the box every microphone is drawn in, in its own units.
        constexpr Vec2 K_BOX{100.0f, 120.0f};

        constexpr Color K_BLACK = rgba(30, 30, 32);
        constexpr Color K_GRAPHITE = rgba(62, 62, 66);
        constexpr Color K_STEEL = rgba(186, 188, 192);
        constexpr Color K_BRONZE = rgba(120, 104, 80);

        using SushiDSP::room::MicrophoneKind;

        /// @brief Draws a round part seen from its side: darker at its edges, a light along it.
        void draw_barrel(const Canvas& canvas, const Rect& rect, Color color, float radius)
        {
            const Color shadow = mix(color, rgba(0, 0, 0), 0.4f);
            const Color light = mix(color, rgba(255, 255, 255), 0.28f);
            canvas.fill(rect, shadow, radius);
            canvas.fill({rect.x + 0.1f * rect.w, rect.y, 0.72f * rect.w, rect.h}, color, radius);
            canvas.fill({rect.x + 0.24f * rect.w, rect.y + 1.0f, 0.14f * rect.w, rect.h - 2.0f},
                        light, radius);
        }

        /// @brief Draws a round body that narrows from its top to its foot.
        void draw_taper(const Canvas& canvas, const Rect& rect, float foot, Color color)
        {
            const float in = 0.5f * (rect.w - foot);
            const float right = rect.x + rect.w;
            const float low = rect.y + rect.h;
            canvas.polygon({{rect.x, rect.y}, {right, rect.y}, {right - in, low},
                            {rect.x + in, low}},
                           mix(color, rgba(0, 0, 0), 0.4f));
            canvas.polygon({{rect.x + 0.1f * rect.w, rect.y}, {right - 0.16f * rect.w, rect.y},
                            {right - in - 0.16f * foot, low}, {rect.x + in + 0.1f * foot, low}},
                           color);
            canvas.polygon({{rect.x + 0.24f * rect.w, rect.y}, {rect.x + 0.38f * rect.w, rect.y},
                            {rect.x + in + 0.38f * foot, low}, {rect.x + in + 0.24f * foot, low}},
                           mix(color, rgba(255, 255, 255), 0.22f));
        }

        /// @brief Draws the wires of a grille over a rectangle.
        /// @param step The distance between two wires; a value of 0 leaves that direction out.
        void draw_mesh(const Canvas& canvas, const Rect& rect, Vec2 step, Color color)
        {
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
        void draw_condenser(const Canvas& canvas)
        {
            draw_barrel(canvas, {38.0f, 8.0f, 24.0f, 26.0f}, K_STEEL, 4.0f);
            canvas.fill({40.0f, 13.0f, 20.0f, 4.0f}, K_BLACK, 1.0f);
            canvas.fill({40.0f, 20.0f, 20.0f, 4.0f}, K_BLACK, 1.0f);
            canvas.fill({40.0f, 27.0f, 20.0f, 4.0f}, K_BLACK, 1.0f);
            draw_barrel(canvas, {36.5f, 34.0f, 27.0f, 76.0f}, K_STEEL, 2.0f);
            canvas.line({37.0f, 40.0f}, {63.0f, 40.0f}, K_GRAPHITE);
            draw_barrel(canvas, {40.0f, 110.0f, 20.0f, 7.0f}, K_GRAPHITE, 1.0f);
        }

        /// @brief Draws a flat-topped head over a ring and a body that narrows.
        void draw_ms57(const Canvas& canvas)
        {
            draw_barrel(canvas, {35.0f, 6.0f, 30.0f, 27.0f}, K_GRAPHITE, 3.0f);
            draw_mesh(canvas, {36.0f, 11.0f, 28.0f, 21.0f}, {4.0f, 0.0f}, K_BLACK);
            canvas.fill({34.0f, 5.0f, 32.0f, 5.0f}, K_STEEL, 2.0f);
            draw_barrel(canvas, {31.0f, 33.0f, 38.0f, 10.0f}, K_BLACK, 2.0f);
            draw_taper(canvas, {32.0f, 43.0f, 36.0f, 58.0f}, 23.0f, K_GRAPHITE);
            canvas.fill({38.0f, 56.0f, 22.0f, 5.0f}, K_STEEL, 1.0f);
            draw_barrel(canvas, {39.0f, 101.0f, 22.0f, 16.0f}, K_BLACK, 1.0f);
        }

        /// @brief Draws a long square head that runs into a heavy body with a ring at its foot.
        void draw_dm421(const Canvas& canvas)
        {
            draw_barrel(canvas, {27.0f, 4.0f, 46.0f, 50.0f}, K_BLACK, 9.0f);
            draw_mesh(canvas, {31.0f, 10.0f, 38.0f, 40.0f}, {6.0f, 5.0f}, K_GRAPHITE);
            draw_taper(canvas, {27.0f, 54.0f, 46.0f, 46.0f}, 34.0f, K_BLACK);
            canvas.line({29.0f, 58.0f}, {71.0f, 58.0f}, K_STEEL, 1.5f);
            draw_barrel(canvas, {33.0f, 100.0f, 34.0f, 9.0f}, K_GRAPHITE, 2.0f);
            draw_barrel(canvas, {39.0f, 109.0f, 22.0f, 8.0f}, K_BLACK, 1.0f);
        }

        /// @brief Draws a flat body with a wide grille on its face.
        void draw_e960(const Canvas& canvas)
        {
            canvas.shade({25.0f, 6.0f, 50.0f, 82.0f}, K_GRAPHITE, K_BLACK, 13.0f);
            canvas.shade({31.0f, 12.0f, 38.0f, 48.0f}, K_STEEL, rgba(120, 122, 128), 8.0f);
            draw_mesh(canvas, {33.0f, 14.0f, 34.0f, 44.0f}, {4.0f, 4.0f}, K_GRAPHITE);
            canvas.fill({38.0f, 70.0f, 24.0f, 4.0f}, K_STEEL, 1.0f);
            draw_taper(canvas, {37.0f, 88.0f, 26.0f, 16.0f}, 20.0f, K_BLACK);
            draw_barrel(canvas, {40.0f, 104.0f, 20.0f, 13.0f}, K_STEEL, 1.0f);
        }

        /// @brief Draws a broad slotted head held by a yoke on a thin stem.
        void draw_ribbon(const Canvas& canvas)
        {
            canvas.lines({{21.0f, 40.0f}, {21.0f, 84.0f}, {79.0f, 84.0f}, {79.0f, 40.0f}},
                         K_STEEL, 4.0f);
            draw_barrel(canvas, {28.0f, 4.0f, 44.0f, 58.0f}, K_BRONZE, 10.0f);
            canvas.fill({33.0f, 11.0f, 34.0f, 44.0f}, K_BLACK, 5.0f);
            draw_mesh(canvas, {33.0f, 13.0f, 34.0f, 40.0f}, {5.0f, 0.0f}, K_BRONZE);
            draw_barrel(canvas, {34.0f, 62.0f, 32.0f, 16.0f}, K_BRONZE, 3.0f);
            canvas.disc({21.0f, 40.0f}, 5.0f, K_GRAPHITE);
            canvas.disc({79.0f, 40.0f}, 5.0f, K_GRAPHITE);
            draw_barrel(canvas, {44.0f, 84.0f, 12.0f, 33.0f}, K_STEEL, 1.0f);
        }

        /// @brief Holds the draught of one microphone.
        struct MicrophonePicture
        {
                MicrophoneKind kind;                ///< Names the microphone.
                void (*draw)(const Canvas& canvas); ///< Draws it in the box.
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
        // A plate of one brightness carries dark and light bodies in every theme.
        canvas.shade(rect, rgba(168, 160, 148), rgba(116, 109, 100), 5.0f);
        const float scale = std::min((rect.w - 2.0f * K_MARGIN) / K_BOX.x,
                                     (rect.h - 2.0f * K_MARGIN) / K_BOX.y);
        const Vec2 middle = rect.centre();
        const Canvas box = canvas
                               .moved({middle.x - 0.5f * scale * K_BOX.x,
                                       middle.y - 0.5f * scale * K_BOX.y})
                               .scaled(scale);
        K_PICTURES[static_cast<std::size_t>(kind)].draw(box);
    }
} // namespace ui
