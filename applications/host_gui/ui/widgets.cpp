/**************************************************************************/
/* widgets.cpp                                                            */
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
 * @file widgets.cpp
 * @brief Implements the GUI's own controls.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/widgets.hpp"

#include <algorithm>
#include <cmath>

#include "ui/knob_math.hpp"
#include "ui/level_text.hpp"
#include "ui/number_entry.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the marks drawn beside a fader.
        constexpr int K_FADER_TICKS = 5;

        /// @brief Holds how much pointer travel one wheel notch stands for, in pixels.
        constexpr float K_WHEEL_TRAVEL = 6.0f;

        /// @brief Holds the radius of a slider's handle.
        constexpr float K_HANDLE_RADIUS = 6.5f;

        /// @brief Returns the height of a fader's cap.
        float fader_cap_height(const Rect& rect) noexcept
        {
            return std::min(0.62f * rect.w, 0.28f * rect.h);
        }

        /// @brief Returns a button's face for its state.
        Color face_of(const Press& press, bool lit)
        {
            const Palette& colors = palette();
            const Color rest = lit ? colors.well : colors.button;
            return press.hovered ? mix(rest, colors.ink, press.held ? 0.22f : 0.12f) : rest;
        }

        /// @brief Moves a choice to the step a drag has reached, one step a wheel notch, and to
        /// its default on a double click.
        /// @param pixels_down How far the pointer went down this frame.
        void turn_choice(const Press& press, const SushiDSP::ParameterDescriptor& param,
                         float& value, float pixels_down)
        {
            // The place between two steps outlives the frame, so a slow drag adds up to a step.
            float& place = *ImGui::GetStateStorage()->GetFloatRef(ImGui::GetItemID(), value);
            if (press.pressed || !press.held)
            {
                const float from = press.doubled ? param.default_value : value;
                place = std::clamp(from + wheel_step(press), param.min, param.max);
            }
            else
            {
                place = apply_step_drag(param, place, pixels_down, ImGui::GetIO().KeyShift);
            }
            value = std::round(place);
        }

        /// @brief Lets the right button on a control type its value.
        void type_value(const Press& press, const SushiDSP::ParameterDescriptor& param,
                        float& value, const NumberForm& form)
        {
            const bool has_number = param.kind != SushiDSP::ParamKind::Boolean &&
                                    param.kind != SushiDSP::ParamKind::Choice;
            ImGui::PushID(static_cast<int>(ImGui::GetItemID()));
            if (number_is_asked("type", press.menu && has_number))
            {
                ask_value("type", param, value, form);
            }
            ImGui::PopID();
        }

        /// @brief Applies a frame of the pointer to a parameter and shows its value on hover.
        /// @param pixels_down How far the pointer went down, counted while the control is held.
        /// @return True when the value changed.
        bool turn(const Press& press, const SushiDSP::ParameterDescriptor& param, float& value,
                  float pixels_down, const NumberForm& form)
        {
            const ImGuiIO& io = ImGui::GetIO();
            const float before = value;
            if (param.kind == SushiDSP::ParamKind::Choice)
            {
                turn_choice(press, param, value, pixels_down);
            }
            else if (press.doubled)
            {
                value = param.default_value;
            }
            else
            {
                const float wheel = press.hovered ? -io.MouseWheel * K_WHEEL_TRAVEL : 0.0f;
                const float travel = (press.held ? pixels_down : 0.0f) + wheel;
                if (travel != 0.0f)
                {
                    value = normalized_to_value(
                        param, apply_drag(value_to_normalized(param, value), travel, io.KeyShift));
                }
            }
            value_tip(press, param, value, form);
            type_value(press, param, value, form);
            return value != before;
        }
    } // namespace

    Press press_area(const Canvas& canvas, const char* id, const Rect& rect)
    {
        ImGui::SetCursorScreenPos(canvas.at({rect.x, rect.y}));
        Press press;
        press.clicked = ImGui::InvisibleButton(id, ImVec2(std::max(1.0f, rect.w * canvas.scale()),
                                                          std::max(1.0f, rect.h * canvas.scale())));
        press.hovered = ImGui::IsItemHovered();
        press.pressed = ImGui::IsItemActivated();
        press.held = ImGui::IsItemActive();
        press.doubled = press.hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
        press.menu = press.hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);
        return press;
    }

    void value_tip(const Press& press, const SushiDSP::ParameterDescriptor& param, float value,
                   const NumberForm& form)
    {
        if (press.hovered || press.held)
        {
            ImGui::SetTooltip("%s  %s", param.label, form.write(param, value).c_str());
        }
    }

    float wheel_step(const Press& press)
    {
        const float wheel = press.hovered ? ImGui::GetIO().MouseWheel : 0.0f;
        return wheel > 0.0f ? 1.0f : wheel < 0.0f ? -1.0f : 0.0f;
    }

    void tip(const std::string& text)
    {
        if (!text.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal))
        {
            ImGui::SetTooltip("%s", text.c_str());
        }
    }

    void place_popup(const Canvas& canvas, const Rect& button, PopupSide side)
    {
        constexpr float K_POPUP_GAP = 4.0f;
        if (side == PopupSide::Under)
        {
            ImGui::SetNextWindowPos(canvas.at({button.x, button.y + button.h + K_POPUP_GAP}));
            return;
        }
        ImGui::SetNextWindowPos(canvas.at({button.x, button.y - K_POPUP_GAP}), ImGuiCond_Always,
                                ImVec2(0.0f, 1.0f));
    }

    bool icon_button(const Canvas& canvas, const char* id, const Rect& rect, Icon icon, bool lit,
                     const std::string& help)
    {
        const Press press = press_area(canvas, id, rect);
        tip(help);
        const Palette& colors = palette();
        canvas.fill(rect, face_of(press, lit), 4.0f);
        if (lit)
        {
            canvas.outline(rect.inset(0.5f), with_opacity(colors.accent, 0.6f), 4.0f);
        }
        draw_icon(canvas, icon, rect.centre(), lit ? colors.accent : colors.ink);
        return press.clicked;
    }

    bool power_button(const Canvas& canvas, const Rect& rect, bool on, const std::string& what)
    {
        const Press press = press_area(canvas, "power", rect);
        tip(on ? "Switch " + what + " off. It is silent and not computed"
               : "Switch " + what + " on");
        const Palette& colors = palette();
        canvas.fill(rect, face_of(press, on), 4.0f);
        draw_icon(canvas.moved(rect.centre()).scaled(0.75f), Icon::Power, {0.0f, 0.0f},
                  on ? colors.accent : colors.dim);
        return press.clicked;
    }

    bool text_button(const Canvas& canvas, const char* id, const Rect& rect,
                     const std::string& label, std::optional<Color> lit, const std::string& help)
    {
        const Press press = press_area(canvas, id, rect);
        tip(help);
        const Palette& colors = palette();
        const Color face = lit.has_value() ? *lit : face_of(press, false);
        const Palette& dark = palette_of(ThemeKind::Dark);
        const Color ink = lit.has_value() ? contrast_ink(*lit, dark.background, dark.ink)
                                          : colors.ink;
        canvas.fill(rect, face, 4.0f);
        const float size = std::min(17.0f, rect.h * 0.62f);
        canvas.text_within(rect.centre(), rect.w - 6.0f, label,
                           {FontFace::Condensed, size, ink, Align::Centre});
        return press.clicked;
    }

    void text_plate(const Canvas& canvas, Vec2 centre, const std::string& text,
                    const TextStyle& style)
    {
        const float width = canvas.text_width(text, style) + 16.0f;
        canvas.fill(rect_around(centre, {width, style.size + 8.0f}),
                    with_opacity(palette_of(ThemeKind::Dark).background, 0.72f), 4.0f);
        canvas.text(centre, text, style);
    }

    int step_buttons(const Canvas& canvas, const char* id, const Rect& rect,
                     const std::string& help)
    {
        const float half = 0.5f * rect.h - 1.0f;
        const Rect upper{rect.x, rect.y, rect.w, half};
        const Rect lower{rect.x, rect.y + half + 2.0f, rect.w, half};
        ImGui::PushID(id);
        const Press up = press_area(canvas, "up", upper);
        tip(help);
        const Press down = press_area(canvas, "down", lower);
        tip(help);
        ImGui::PopID();
        const Color ink = palette().ink;
        canvas.fill(upper, face_of(up, false), 3.0f);
        canvas.fill(lower, face_of(down, false), 3.0f);
        draw_icon(canvas, Icon::Up, upper.centre(), ink);
        draw_icon(canvas, Icon::Down, lower.centre(), ink);
        return up.clicked ? -1 : down.clicked ? 1 : 0;
    }

    KnobSkin panel_knob_skin()
    {
        const Palette& colors = palette();
        const ThemeLight lighting = theme_light();
        return KnobSkin{colors.dim, tint_albedo(rgba(18, 18, 20), lighting),
                        tint_albedo(rgba(84, 84, 88), lighting),
                        tint_albedo(rgba(26, 26, 28), lighting),
                        tint_albedo(rgba(244, 244, 246), lighting)};
    }

    void draw_knob(const Canvas& canvas, Vec2 centre, float radius, float normalized,
                   const KnobSkin& skin, int marks)
    {
        const ThemeLight lighting = theme_light();
        const auto on_circle = [centre](float angle, float reach)
        {
            return Vec2{centre.x + std::cos(angle) * reach, centre.y + std::sin(angle) * reach};
        };
        // A knob of a thumbnail is too small for its marks to be told apart.
        if (radius * canvas.scale() > 9.0f)
        {
            for (int mark = 0; mark < marks; ++mark)
            {
                const float angle =
                    normalized_to_angle(static_cast<float>(mark) / static_cast<float>(marks - 1));
                canvas.line(on_circle(angle, radius * 1.16f), on_circle(angle, radius * 1.33f),
                            skin.ticks, radius * 0.055f);
            }
        }
        canvas.disc({centre.x + radius * 0.05f, centre.y + radius * 0.16f}, radius * 1.05f,
                    with_opacity(lighting.shadow, 0.35f));
        canvas.shade_disc(centre, radius, mix(skin.rim, skin.cap_top, 0.35f), skin.rim);
        canvas.shade_disc(centre, radius * 0.76f, skin.cap_top, skin.cap_bottom);
        canvas.ring(centre, radius * 0.76f, with_opacity(skin.pointer, 0.16f), radius * 0.03f);
        const float angle = normalized_to_angle(normalized);
        canvas.line(on_circle(angle, radius * 0.30f), on_circle(angle, radius * 0.94f),
                    skin.pointer, std::max(radius * 0.12f, 1.0f));
    }

    bool knob(const Canvas& canvas, const char* id, Vec2 centre, float radius, const KnobSkin& skin,
              const SushiDSP::ParameterDescriptor& param, float& value, const NumberForm& form)
    {
        const float reach = 2.3f * radius;
        const Press press = press_area(canvas, id, rect_around(centre, {reach, reach}));
        const bool changed = turn(press, param, value, ImGui::GetIO().MouseDelta.y, form);
        draw_knob(canvas, centre, radius, value_to_normalized(param, value), skin,
                  knob_marks(param));
        if (press.hovered || press.held)
        {
            canvas.arc(centre, radius * 1.08f, K_KNOB_START_RADIANS,
                       normalized_to_angle(value_to_normalized(param, value)), palette().accent,
                       radius * 0.09f);
        }
        return changed;
    }

    float fader_y(const Rect& rect, float normalized) noexcept
    {
        const float cap_height = fader_cap_height(rect);
        return rect.y + 0.5f * cap_height + (rect.h - cap_height) * (1.0f - normalized);
    }

    void draw_fader(const Canvas& canvas, const Rect& rect, float normalized, Color cap,
                    Color ticks)
    {
        const float middle = rect.x + 0.5f * rect.w;
        const float cap_height = fader_cap_height(rect);
        for (int tick = 0; tick < K_FADER_TICKS; ++tick)
        {
            const float y =
                fader_y(rect, static_cast<float>(tick) / static_cast<float>(K_FADER_TICKS - 1));
            canvas.line({rect.x, y}, {rect.x + rect.w, y}, with_opacity(ticks, 0.55f), 1.0f);
        }
        const ThemeLight lighting = theme_light();
        canvas.fill({middle - 2.5f, rect.y, 5.0f, rect.h}, tint_albedo(rgba(8, 8, 10), lighting),
                    2.5f);
        const float y = fader_y(rect, normalized);
        const Rect body = rect_around({middle, y}, {rect.w, cap_height});
        canvas.fill({body.x + 1.0f, body.y + 2.5f, body.w, body.h},
                    with_opacity(lighting.shadow, 0.35f), 3.0f);
        canvas.shade(body, mix(cap, lighting.key, 0.18f), mix(cap, lighting.shadow, 0.32f), 3.0f);
        canvas.line({body.x + 1.0f, y}, {body.x + body.w - 1.0f, y},
                    with_opacity(lighting.shadow, 0.67f), 2.0f);
    }

    bool fader(const Canvas& canvas, const char* id, const Rect& rect, Color cap, Color ticks,
               const SushiDSP::ParameterDescriptor& param, float& value)
    {
        const Press press = press_area(canvas, id, rect);
        // The cap follows the pointer one to one over the fader's own travel.
        const float travel = (rect.h - fader_cap_height(rect)) * canvas.scale();
        const float gain = K_KNOB_DRAG_PIXELS / std::max(1.0f, travel);
        const bool changed =
            turn(press, param, value, ImGui::GetIO().MouseDelta.y * gain, K_VALUE_FORM);
        draw_fader(canvas, rect, value_to_normalized(param, value), cap, ticks);
        return changed;
    }

    bool slider(const Canvas& canvas, const char* id, const Rect& rect, bool middle_out,
                const SushiDSP::ParameterDescriptor& param, float& value, const NumberForm& form)
    {
        const Press press = press_area(canvas, id, rect);
        // The handle stays inside the track, so a track lines up with the texts above it.
        const float travel = rect.w - 2.0f * K_HANDLE_RADIUS;
        const float gain = K_KNOB_DRAG_PIXELS / std::max(1.0f, travel * canvas.scale());
        const bool changed =
            turn(press, param, value, -ImGui::GetIO().MouseDelta.x * gain, form);
        const Palette& colors = palette();
        const float y = rect.centre().y;
        const float at = rect.x + K_HANDLE_RADIUS + travel * value_to_normalized(param, value);
        const float from = middle_out ? rect.x + 0.5f * rect.w : rect.x;
        canvas.fill({rect.x, y - 2.0f, rect.w, 4.0f}, colors.well, 2.0f);
        canvas.fill({std::min(from, at), y - 2.0f, std::fabs(at - from), 4.0f},
                    with_opacity(colors.accent, 0.8f), 2.0f);
        if (middle_out)
        {
            canvas.line({from, y - 5.0f}, {from, y + 5.0f}, colors.edge, 1.0f);
        }
        canvas.disc({at, y}, K_HANDLE_RADIUS,
                    press.hovered ? colors.ink : mix(colors.ink, colors.dim, 0.3f));
        return changed;
    }

    void draw_rocker(const Canvas& canvas, const Rect& rect, bool on)
    {
        const ThemeLight lighting = theme_light();
        const Color lit = tint_albedo(rgba(218, 52, 40), lighting);
        const Color dark = tint_albedo(rgba(54, 18, 16), lighting);
        canvas.fill(rect, tint_albedo(rgba(12, 12, 14), lighting), 0.12f * rect.w);
        const Rect face = rect.inset(0.1f * rect.w);
        canvas.shade(face, on ? mix(lit, lighting.key, 0.22f) : mix(dark, lit, 0.12f),
                     on ? lit : dark, 0.08f * rect.w);
        const float third = rect.h * (on ? 0.32f : 0.68f);
        canvas.line({rect.centre().x, rect.y + third - 0.08f * rect.h},
                    {rect.centre().x, rect.y + third + 0.08f * rect.h},
                    with_opacity(lighting.key, 0.75f), 0.07f * rect.w);
    }

    bool rocker(const Canvas& canvas, const char* id, const Rect& rect, bool on,
                const std::string& help)
    {
        const Press press = press_area(canvas, id, rect);
        tip(help);
        draw_rocker(canvas, rect, on);
        return press.clicked;
    }

    void level_meter(const Canvas& canvas, const Rect& rect, float peak)
    {
        const Palette& colors = palette();
        const float fill = decibels_to_fill(peak_to_decibels(peak));
        canvas.fill(rect, colors.well, 2.0f);
        Rect level{rect.x, rect.y, rect.w * fill, rect.h};
        if (rect.h > rect.w)
        {
            level = Rect{rect.x, rect.y + rect.h * (1.0f - fill), rect.w, rect.h * fill};
        }
        if (fill > 0.01f)
        {
            canvas.fill(level, peak >= 1.0f ? colors.meter_hot : colors.meter, 2.0f);
        }
    }
} // namespace ui
