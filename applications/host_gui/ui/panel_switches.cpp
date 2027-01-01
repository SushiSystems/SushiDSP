/**************************************************************************/
/* panel_switches.cpp                                                     */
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
 * @file panel_switches.cpp
 * @brief Implements the drawings of a plate's levers, buttons, jacks, lamps and pull collars.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/panel_switches.hpp"

#include <algorithm>
#include <cmath>

#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the lit red of a lamp and of a button that is in.
        constexpr Color K_LIT = rgba(255, 70, 44);

        /// @brief Holds the metal of nuts and levers under white light.
        constexpr Color K_METAL_LIGHT = rgba(226, 226, 228), K_METAL_DARK = rgba(110, 110, 114);

        /// @brief Holds the black of holes and shadows under white light.
        constexpr Color K_HOLE = rgba(10, 10, 12);
    } // namespace

    Vec2 lever_tip(const Rect& area, StepWay way, int steps, int step) noexcept
    {
        const float along = static_cast<float>(step) / static_cast<float>(steps - 1);
        const Vec2 middle = area.centre();
        switch (way)
        {
        case StepWay::Down:
            return {middle.x, area.y + along * area.h};
        case StepWay::Left:
            return {area.x + (1.0f - along) * area.w, middle.y};
        case StepWay::Up:
            break;
        }
        return {middle.x, area.y + (1.0f - along) * area.h};
    }

    int step_beside(const Rect& area, StepWay way, int steps, Vec2 point) noexcept
    {
        const Vec2 first = lever_tip(area, way, steps, 0);
        const Vec2 last = lever_tip(area, way, steps, steps - 1);
        const float length = way == StepWay::Left ? last.x - first.x : last.y - first.y;
        const float along = way == StepWay::Left ? point.x - first.x : point.y - first.y;
        const float place = along / length * static_cast<float>(steps - 1);
        return std::clamp(static_cast<int>(std::lround(place)), 0, steps - 1);
    }

    void draw_lever(const Canvas& canvas, const Rect& area, Vec2 tip)
    {
        const ThemeLight lighting = theme_light();
        const Color hole = tint_albedo(K_HOLE, lighting);
        const Color metal_light = tint_albedo(K_METAL_LIGHT, lighting);
        const Color metal_dark = tint_albedo(K_METAL_DARK, lighting);
        const Vec2 foot = area.centre();
        const float nut = 0.5f * std::min(area.w, area.h);
        canvas.disc({foot.x + 1.0f, foot.y + 2.0f}, nut, with_opacity(lighting.shadow, 0.45f));
        canvas.shade_disc(foot, nut, metal_light, metal_dark);
        canvas.disc(foot, 0.6f * nut, hole);
        // The tip stays inside the lever's way, whose ends its rounded head touches.
        const float reach = 0.72f;
        const Vec2 head{foot.x + reach * (tip.x - foot.x), foot.y + reach * (tip.y - foot.y)};
        canvas.line(foot, {head.x + 1.0f, head.y + 2.0f}, with_opacity(lighting.shadow, 0.45f),
                    0.8f * nut);
        canvas.line(foot, head, metal_dark, 0.75f * nut);
        canvas.shade_disc(head, 0.55f * nut, lighting.key, metal_dark);
    }

    void draw_push_button(const Canvas& canvas, const Rect& area, bool in)
    {
        const ThemeLight lighting = theme_light();
        const Color hole = tint_albedo(K_HOLE, lighting);
        canvas.fill(area, hole, 2.5f);
        const Rect cap = area.inset(in ? 3.0f : 1.5f);
        const Color top = in ? mix(K_LIT, lighting.key, 0.25f) : tint_albedo(rgba(236, 236, 238), lighting);
        const Color bottom = in ? K_LIT : tint_albedo(rgba(148, 148, 152), lighting);
        canvas.shade(cap, top, bottom, 2.0f);
        canvas.outline(cap, with_opacity(lighting.shadow, 0.5f), 2.0f);
    }

    void draw_jack(const Canvas& canvas, Vec2 centre, float radius, bool plugged)
    {
        const ThemeLight lighting = theme_light();
        const Color hole = tint_albedo(K_HOLE, lighting);
        canvas.disc({centre.x + 1.0f, centre.y + 2.0f}, radius,
                    with_opacity(lighting.shadow, 0.45f));
        canvas.shade_disc(centre, radius, tint_albedo(K_METAL_LIGHT, lighting),
                          tint_albedo(K_METAL_DARK, lighting));
        canvas.ring(centre, 0.72f * radius, with_opacity(lighting.shadow, 0.5f), 1.0f);
        canvas.disc(centre, 0.5f * radius, hole);
        if (plugged)
        {
            canvas.disc(centre, 0.95f * radius, tint_albedo(rgba(28, 28, 30), lighting));
            canvas.ring(centre, 0.95f * radius, with_opacity(K_LIT, 0.9f), 2.0f);
            canvas.shade_disc(centre, 0.45f * radius, tint_albedo(rgba(116, 116, 120), lighting),
                              tint_albedo(rgba(50, 50, 54), lighting));
        }
    }

    void draw_lamp(const Canvas& canvas, Vec2 centre, float radius, bool lit)
    {
        const ThemeLight lighting = theme_light();
        if (lit)
        {
            canvas.disc(centre, 1.9f * radius, with_opacity(K_LIT, 0.28f));
        }
        canvas.shade_disc(centre, radius, tint_albedo(K_METAL_LIGHT, lighting),
                          tint_albedo(K_METAL_DARK, lighting));
        canvas.disc(centre, 0.76f * radius, lit ? K_LIT : rgba(76, 20, 12));
        canvas.disc({centre.x - 0.22f * radius, centre.y - 0.25f * radius}, 0.2f * radius,
                    with_opacity(lighting.key, lit ? 0.7f : 0.25f));
    }

    void draw_pull(const Canvas& canvas, const Rect& area, bool out, const std::string& word,
                   Color ink)
    {
        const float radius = 0.5f * area.h;
        if (out)
        {
            canvas.fill(area, K_LIT, radius);
        }
        canvas.outline(area, with_opacity(ink, out ? 0.9f : 0.45f), radius);
        canvas.text_within(
            area.centre(), area.w - 8.0f, word,
            {FontFace::Condensed, 0.78f * area.h, out ? theme_light().key : ink, Align::Centre});
    }
} // namespace ui
