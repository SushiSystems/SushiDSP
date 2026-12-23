/**************************************************************************/
/* tuner_view.cpp                                                         */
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
 * @file tuner_view.cpp
 * @brief Implements the tuner's page.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/tuner_view.hpp"

#include <cmath>
#include <cstdio>
#include <optional>
#include <string>

#include <imgui.h>

#include "ui/gear_view.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds how far from the pitch still counts as in tune, in cents.
        constexpr double K_IN_TUNE_CENTS = 3.0;

        /// @brief Holds the angle the dial spans to either side, in radians.
        constexpr float K_SPAN = 0.92f;

        /// @brief Returns the point of the dial at a number of cents and a radius.
        Vec2 on_dial(Vec2 hub, float radius, double cents)
        {
            const float angle = static_cast<float>(cents / 50.0) * K_SPAN;
            return {hub.x + radius * std::sin(angle), hub.y - radius * std::cos(angle)};
        }
    } // namespace

    void draw_tuner_view(const Canvas& canvas, Vec2 size, const Tuner& tuner, bool& muted,
                         Page& page)
    {
        const Palette& colors = palette();
        const float height = size.y - K_GEAR_BAR_HEIGHT;
        canvas.shade({0.0f, 0.0f, size.x, height}, mix(colors.panel, colors.background, 0.4f),
                     colors.panel);
        const float radius = std::min(0.72f * height, 0.36f * size.x);
        const Vec2 hub{0.5f * size.x, 0.5f * height + 0.42f * radius};

        const std::optional<Note> note = tuner.note();
        const bool tuned = note.has_value() && std::fabs(note->cents) <= K_IN_TUNE_CENTS;
        const Color lit = tuned ? colors.meter : colors.accent;
        for (int cents = -50; cents <= 50; cents += 5)
        {
            const bool tenth = cents % 10 == 0;
            const bool middle = cents == 0;
            canvas.line(on_dial(hub, radius, cents),
                        on_dial(hub, radius - (middle ? 30.0f : tenth ? 18.0f : 10.0f), cents),
                        middle ? (tuned ? colors.meter : colors.ink) : colors.edge,
                        middle ? 4.0f : 2.0f);
            if (cents % 25 == 0 && !middle)
            {
                canvas.text(on_dial(hub, radius + 16.0f, cents),
                            (cents > 0 ? "+" : "") + std::to_string(cents),
                            {FontFace::Condensed, 15.0f, colors.dim, Align::Centre});
            }
        }
        if (note.has_value())
        {
            canvas.line(on_dial(hub, 0.52f * radius, note->cents),
                        on_dial(hub, radius - 34.0f, note->cents), lit, 5.0f);
            const TextStyle letter{FontFace::Condensed, 78.0f, lit, Align::Centre};
            const Vec2 at{hub.x, hub.y - 0.24f * radius};
            canvas.text(at, note->name, letter);
            canvas.text({at.x + 0.5f * canvas.text_width(note->name, letter) + 16.0f, at.y + 32.0f},
                        std::to_string(note->octave), {FontFace::Condensed, 30.0f, colors.dim});
            char reading[64];
            std::snprintf(reading, sizeof(reading), "%+.0f cents     %.1f Hz", note->cents,
                          tuner.frequency_hz());
            canvas.text({hub.x, at.y + 76.0f}, reading,
                        {FontFace::Regular, 17.0f, colors.ink, Align::Centre});
        }
        else
        {
            canvas.text({hub.x, hub.y - 0.24f * radius}, "Play one string",
                        {FontFace::Condensed, 32.0f, colors.dim, Align::Centre});
        }

        const float top = size.y - K_GEAR_BAR_HEIGHT;
        canvas.fill({0.0f, top, size.x, K_GEAR_BAR_HEIGHT}, colors.bar);
        canvas.fill({0.0f, top, size.x, 1.0f}, colors.edge);
        canvas.text({0.5f * size.x, top + 0.5f * K_GEAR_BAR_HEIGHT}, "Tuner",
                    {FontFace::Condensed, 18.0f, colors.ink, Align::Centre});
        ImGui::PushID("tuner");
        if (text_button(canvas, "mute", {14.0f, top + 9.0f, 90.0f, 34.0f}, "Mute",
                        muted ? std::optional<Color>(colors.refusal) : std::nullopt,
                        "Silence the rig while you tune"))
        {
            muted = !muted;
        }
        if (icon_button(canvas, "gear", {size.x - 60.0f, top + 7.0f, 46.0f, 38.0f}, Icon::Close,
                        false, "Back to the gear"))
        {
            page = Page::Gear;
        }
        ImGui::PopID();
    }
} // namespace ui
