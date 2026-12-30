/**************************************************************************/
/* ruler.cpp                                                              */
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
 * @file ruler.cpp
 * @brief Implements the ruler of the tracks page.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/ruler.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include <imgui.h>

#include "ui/musical_grid.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds how near an edge of the stretch the pointer takes hold of it.
        constexpr float K_EDGE_REACH = 7.0f;

        /// @brief Holds how near two bar numbers stand.
        constexpr float K_LEAST_NUMBER_SPACING = 34.0f;

        /// @brief Returns the colour of the marked stretch: the loop's, the punch's or neither's.
        Color span_color(const RulerSpan& span)
        {
            const Palette& colors = palette();
            return span.punched  ? colors.refusal
                   : span.looped ? colors.accent
                                 : colors.dim;
        }

        /// @brief Draws the marked stretch with its two handles.
        void draw_span(const Canvas& canvas, float width, const RulerSpan& span,
                       const TimelineScale& scale)
        {
            if (!span.is_marked())
            {
                return;
            }
            const float left = std::clamp(scale.x_of(span.begin_frame), 0.0f, width);
            const float right = std::clamp(scale.x_of(span.end_frame), 0.0f, width);
            const Color color = span_color(span);
            canvas.fill({left, 1.0f, right - left, Ruler::K_BAND - 2.0f}, with_opacity(color, 0.6f),
                        3.0f);
            canvas.fill({left, 1.0f, 4.0f, Ruler::K_BAND - 2.0f}, color, 2.0f);
            canvas.fill({right - 4.0f, 1.0f, 4.0f, Ruler::K_BAND - 2.0f}, color, 2.0f);
            const std::string label = span.looped && span.punched ? "Loop, punch"
                                      : span.looped               ? "Loop"
                                      : span.punched              ? "Punch"
                                                                  : "";
            canvas.text_within({left + 9.0f, 0.5f * Ruler::K_BAND}, right - left - 14.0f, label,
                               {FontFace::Condensed, 12.0f, palette().ink});
        }
    } // namespace

    void Ruler::work_band(const Canvas& canvas, float width, TapeDeck& tape,
                          const TimelineLook& look,
                          const std::function<std::uint64_t(std::uint64_t)>& snap)
    {
        const Press press = press_area(canvas, "band", {0.0f, 0.0f, width, K_BAND});
        tip("Drag to mark a stretch. Right button: loop it or punch in it");
        if (press.menu)
        {
            ImGui::OpenPopup("span");
        }
        const float x = canvas.from_screen(ImGui::GetIO().MousePos).x;
        const std::uint64_t frame = look.scale.frame_of_x(x);
        const RulerSpan& span = tape.span();
        if (press.held && !drag_.has_value())
        {
            const float left = look.scale.x_of(span.begin_frame);
            const float right = look.scale.x_of(span.end_frame);
            Drag drag;
            drag.before = span;
            drag.still = snap(frame);
            if (span.is_marked() && std::fabs(x - left) <= K_EDGE_REACH)
            {
                drag.still = span.end_frame;
            }
            else if (span.is_marked() && std::fabs(x - right) <= K_EDGE_REACH)
            {
                drag.still = span.begin_frame;
            }
            else if (span.is_marked() && x > left && x < right)
            {
                drag.grabbed = frame;
            }
            drag_ = drag;
        }
        if (!drag_.has_value())
        {
            return;
        }
        if (!press.held)
        {
            drag_.reset();
            return;
        }
        drag_->has_moved =
            drag_->has_moved || ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.0f);
        if (!drag_->has_moved)
        {
            return;
        }
        RulerSpan next = drag_->before;
        if (drag_->grabbed.has_value())
        {
            const std::int64_t wanted = static_cast<std::int64_t>(drag_->before.begin_frame) +
                                        static_cast<std::int64_t>(frame) -
                                        static_cast<std::int64_t>(*drag_->grabbed);
            next.begin_frame =
                snap(static_cast<std::uint64_t>(std::max<std::int64_t>(wanted, 0)));
            next.end_frame =
                next.begin_frame + (drag_->before.end_frame - drag_->before.begin_frame);
        }
        else
        {
            const std::uint64_t moving = snap(frame);
            next.begin_frame = std::min(drag_->still, moving);
            next.end_frame = std::max(drag_->still, moving);
            // A stretch that is drawn for the first time loops.
            next.looped = next.looped || (!drag_->before.is_marked() && !next.punched);
        }
        if (next.is_marked())
        {
            tape.set_span(next);
        }
    }

    void Ruler::draw_menu(TapeDeck& tape)
    {
        if (!ImGui::BeginPopup("span"))
        {
            return;
        }
        RulerSpan span = tape.span();
        ImGui::BeginDisabled(!span.is_marked());
        const bool loops = ImGui::MenuItem("Loop", "L", &span.looped);
        const bool punches = ImGui::MenuItem("Record only inside", nullptr, &span.punched);
        if (loops || punches)
        {
            tape.set_span(span);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Clear the stretch"))
        {
            tape.set_span({});
        }
        ImGui::EndDisabled();
        ImGui::EndPopup();
    }

    void Ruler::draw(const Canvas& canvas, float width, TapeDeck& tape, const TimelineLook& look)
    {
        const Palette& colors = palette();
        const SushiDSP::MusicalClock& clock = tape.musical_clock();
        const GridStep step = grid_step(look.scale, clock, look.feel);
        const bool snaps = look.is_snapping && !ImGui::GetIO().KeyAlt;
        const auto snap = [&](std::uint64_t frame)
        {
            return snaps ? snapped(frame, step, clock) : frame;
        };

        canvas.fill({0.0f, 0.0f, width, K_HEIGHT}, colors.bar);
        canvas.fill({0.0f, 0.0f, width, K_BAND}, colors.well);
        float next_number = 0.0f;
        for (const GridLine& line : grid_lines(look.scale, clock, step, width))
        {
            const bool is_bar = line.mark == GridMark::Bar;
            const float height = is_bar                         ? K_HEIGHT - K_BAND
                                 : line.mark == GridMark::Beat ? 9.0f
                                                                : 5.0f;
            canvas.fill({line.x, K_HEIGHT - height, 1.0f, height},
                        with_opacity(colors.ink, is_bar ? 0.4f : 0.2f));
            if (is_bar && line.x >= next_number)
            {
                canvas.text({line.x + 5.0f, K_BAND + 9.0f}, std::to_string(line.bar),
                            {FontFace::Condensed, 13.0f, colors.dim});
                next_number = line.x + K_LEAST_NUMBER_SPACING;
            }
        }
        draw_span(canvas, width, tape.span(), look.scale);

        ImGui::PushID("ruler");
        work_band(canvas, width, tape, look, snap);
        draw_menu(tape);
        const Press numbers =
            press_area(canvas, "numbers", {0.0f, K_BAND, width, K_HEIGHT - K_BAND});
        if (numbers.menu)
        {
            ImGui::OpenPopup("span");
        }
        if (numbers.held)
        {
            const float x = canvas.from_screen(ImGui::GetIO().MousePos).x;
            tape.transport().seek(snap(look.scale.frame_of_x(x)));
        }
        ImGui::PopID();
    }
} // namespace ui
