/**************************************************************************/
/* mixer_view.cpp                                                         */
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
 * @file mixer_view.cpp
 * @brief Implements the mixer of the whole slots.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/mixer_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include <imgui.h>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "ui/enum_table.hpp"
#include "ui/gear_art.hpp"
#include "ui/gear_view.hpp"
#include "ui/knob_math.hpp"
#include "ui/mixer_model.hpp"
#include "ui/number_entry.hpp"
#include "ui/region.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the narrowest and the widest a strip is drawn.
        constexpr float K_NARROW = 132.0f;
        constexpr float K_WIDE = 158.0f;

        /// @brief Holds the gap between two strips and the wider one between two groups.
        constexpr float K_GAP = 6.0f;
        constexpr float K_GROUP_GAP = 18.0f;

        /// @brief Holds the size of a strip's small buttons, and the step from one to the next.
        constexpr float K_BUTTON = 24.0f;
        constexpr float K_BUTTON_STEP = K_BUTTON + 3.0f;

        /// @brief Holds the opacity of a strip that is switched off.
        constexpr float K_OFF_OPACITY = 0.45f;

        /// @brief Holds the height of the line that names a group.
        constexpr float K_HEADING = 34.0f;

        /// @brief Lists the levels marked beside a fader, in decibels.
        constexpr float K_MARKS[] = {12.0f, 0.0f, -12.0f, -24.0f, -40.0f, -60.0f};

        /// @brief Holds the edits that change which strips there are or sound, made after the last
        /// strip.
        struct StripEdits
        {
                std::optional<SlotId> removed;  ///< Holds a microphone to take out.
                std::optional<SlotId> switched; ///< Holds a slot whose power was pressed.
                bool rewire = false;            ///< True when a microphone changed its strip.
        };

        /// @brief Holds what one kind of strip looks like.
        struct StripRow
        {
                MixerStripKind kind;    ///< Names the kind.
                Color Palette::* color; ///< Holds the color of its name and its fader.
                Icon icon;              ///< Holds the icon above it.
        };

        /// @brief Lists the kinds of strip in the enum's order.
        constexpr StripRow K_STRIPS[] = {
            {MixerStripKind::Cabinet, &Palette::first_cable, Icon::Cabinet},
            {MixerStripKind::Line, &Palette::first_cable, Icon::Tracks},
            {MixerStripKind::Microphone, &Palette::ink, Icon::Microphone},
            {MixerStripKind::FarMicrophones, &Palette::ink, Icon::Room},
            {MixerStripKind::Listener, &Palette::ink, Icon::Room},
            {MixerStripKind::Direct, &Palette::direct_cable, Icon::Tracks},
            {MixerStripKind::Master, &Palette::accent, Icon::Speaker},
        };

        static_assert(is_in_enum_order(K_STRIPS, &StripRow::kind) &&
                          std::size(K_STRIPS) == K_MIXER_STRIP_KIND_COUNT,
                      "every kind of strip has one row, in the enum's order");

        /// @brief Holds the words of one kind of group.
        struct GroupRow
        {
                MixerGroupKind kind; ///< Names the kind.
                const char* name;    ///< Holds its name.
                bool is_numbered;    ///< True when there can be several, told apart by a number.
                const char* whole;   ///< Holds what its power switches.
                const char* sound;   ///< Holds what its mute and its solo work on.
        };

        /// @brief Lists the kinds of group in the enum's order.
        constexpr GroupRow K_GROUPS[] = {
            {MixerGroupKind::Cabinets, "Cabinets", false, "every cabinet's own sound",
             "every cabinet's own sound"},
            {MixerGroupKind::Room, "Room", true, "this room", "the microphones of this room"},
            {MixerGroupKind::Direct, "Direct", false, "the direct path", "the direct path"},
            {MixerGroupKind::Master, "Output", false, "the output", "the output"},
        };

        static_assert(is_in_enum_order(K_GROUPS, &GroupRow::kind) &&
                          std::size(K_GROUPS) == K_MIXER_GROUP_KIND_COUNT,
                      "every kind of group has one row, in the enum's order");

        /// @brief Holds what a strip shows beside its settings.
        struct StripReading
        {
                const SushiDSP::NodeDescriptor* node = nullptr; ///< Describes the strip's controls.
                float peak = 0.0f; ///< Holds the linear peak its meter shows.
                bool on = true;    ///< False when the strip is switched off.
        };

        /// @brief Finds a parameter of a strip's node; nullptr without one.
        const SushiDSP::ParameterDescriptor* parameter_in(const StripReading& reading,
                                                          const char* param_id)
        {
            return reading.node != nullptr ? parameter_of(*reading.node, param_id) : nullptr;
        }

        /// @brief Draws a switch of one letter for a parameter that is on or off.
        /// @return True on the frame it changed.
        bool draw_flag(const Canvas& canvas, const Rect& rect, SlotSettings& slots, SlotId slot,
                       const std::string& param_id, const char* label, Color lit,
                       const char* help)
        {
            const bool on = slots.get_parameter(slot, param_id.c_str()) >= 0.5f;
            ImGui::PushID(static_cast<int>(slot));
            const bool pressed =
                text_button(canvas, param_id.c_str(), rect, label,
                            on ? std::optional<Color>(lit) : std::nullopt, help);
            ImGui::PopID();
            if (pressed)
            {
                slots.set_parameter(slot, param_id.c_str(), on ? 0.0f : 1.0f);
            }
            return pressed;
        }

        /// @brief Draws the mute and the solo of a bus input.
        void draw_mute_and_solo(const Canvas& canvas, Vec2 corner, SlotSettings& slots,
                                const MixerFlags& flags, const char* what)
        {
            const std::string mute = std::string("Mute ") + what;
            const std::string solo = std::string("Hear only ") + what;
            draw_flag(canvas, {corner.x, corner.y, K_BUTTON, K_BUTTON}, slots, flags.bus,
                      flags.mute_id(), "M", palette().refusal, mute.c_str());
            draw_flag(canvas, {corner.x + K_BUTTON_STEP, corner.y, K_BUTTON, K_BUTTON}, slots,
                      flags.bus, flags.solo_id(), "S", palette().notice, solo.c_str());
        }

        /// @brief Draws the power of a strip or a group and notes a press.
        void draw_power(const Canvas& canvas, Vec2 corner, SlotId slot, bool on, const char* what,
                        StripEdits& edits)
        {
            ImGui::PushID(static_cast<int>(slot));
            if (power_button(canvas, {corner.x, corner.y, K_BUTTON, K_BUTTON}, on, what))
            {
                edits.switched = slot;
            }
            ImGui::PopID();
        }

        /// @brief Draws a slider with its name on the left and its value on the right.
        void draw_sweep(const Canvas& canvas, const Rect& rect, SlotSettings& slots, SlotId slot,
                        const SushiDSP::ParameterDescriptor* param, const char* label,
                        bool middle_out)
        {
            if (param == nullptr)
            {
                return;
            }
            const Palette& colors = palette();
            const char* const param_id = param->id;
            float value = slots.get_parameter(slot, param_id);
            const NumberForm& form = middle_out ? K_PAN_FORM : K_VALUE_FORM;
            const float text_y = rect.y + 7.0f;
            canvas.text({rect.x, text_y}, label, {FontFace::Regular, 12.5f, colors.dim});
            ImGui::PushID(static_cast<int>(slot));
            ImGui::PushID("number");
            const bool typed = value_reading(canvas, param_id, {rect.x + rect.w, text_y},
                                             form.write(*param, value),
                                             {FontFace::Regular, 12.5f, colors.dim, Align::Right},
                                             *param, value, form);
            ImGui::PopID();
            if (slider(canvas, param_id, {rect.x, rect.y + 13.0f, rect.w, 14.0f},
                       middle_out, *param, value, form) ||
                typed)
            {
                slots.set_parameter(slot, param_id, value);
            }
            ImGui::PopID();
        }

        /// @brief Draws a strip's fader with the marks and the meter beside it and its level under
        /// it.
        void draw_level(const Canvas& canvas, const Rect& rect, SlotSettings& slots, SlotId slot,
                        Color cap, const StripReading& reading)
        {
            const SushiDSP::ParameterDescriptor* param = parameter_in(reading, "level");
            if (param == nullptr)
            {
                return;
            }
            const Palette& colors = palette();
            const float middle = rect.centre().x;
            const Rect way{middle - 17.0f, rect.y, 34.0f, rect.h - 24.0f};
            for (const float mark : K_MARKS)
            {
                const float y = fader_y(way, value_to_normalized(*param, mark));
                char text[8];
                std::snprintf(text, sizeof(text), "%+.0f", mark);
                canvas.text({middle - 24.0f, y}, mark == 0.0f ? "0" : text,
                            {FontFace::Regular, 11.5f, colors.dim, Align::Right});
                canvas.line({middle + 21.0f, y}, {middle + 29.0f, y}, colors.edge, 1.2f);
            }
            level_meter(canvas, {middle + 33.0f, way.y, 6.0f, way.h}, reading.peak);
            float value = slots.get_parameter(slot, "level");
            ImGui::PushID(static_cast<int>(slot));
            const bool moved =
                fader(canvas, "level", way, cap, with_opacity(colors.edge, 0.0f), *param, value);
            const bool typed = value_reading(
                canvas, "level_number", {middle, rect.y + rect.h - 8.0f},
                value_text(*param, value),
                {FontFace::SemiBold, 13.5f, colors.ink, Align::Centre}, *param, value);
            ImGui::PopID();
            if (moved || typed)
            {
                slots.set_parameter(slot, "level", value);
            }
        }

        /// @brief Draws one strip.
        void draw_strip(const Canvas& own, const Rect& rect, SlotSettings& slots,
                        const MixerStrip& strip, const StripReading& reading, bool far_row,
                        StripEdits& edits)
        {
            const Canvas canvas = own.faded(reading.on ? 1.0f : K_OFF_OPACITY);
            const Palette& colors = palette();
            const StripRow& row = K_STRIPS[static_cast<std::size_t>(strip.kind)];
            const Color color = palette().*row.color;
            canvas.fill(rect, colors.background, 6.0f);
            canvas.outline(rect, colors.edge, 6.0f);
            canvas.fill({rect.x + 10.0f, rect.y, rect.w - 20.0f, 3.0f}, color, 1.5f);

            const Rect inner = rect.inset(12.0f);
            draw_icon(canvas.moved({inner.x + 10.0f, rect.y + 24.0f}).scaled(0.8f),
                      row.icon, {0.0f, 0.0f}, color);
            canvas.text_within({inner.x + 26.0f, rect.y + 24.0f}, inner.w - 26.0f, strip.label,
                               {FontFace::Condensed, 17.0f, color});

            const float sweeps = rect.y + 44.0f;
            draw_sweep(canvas, {inner.x, sweeps, inner.w, 30.0f}, slots, strip.strip,
                       parameter_in(reading, strip.stereo ? "balance" : "pan"), "Pan", true);
            draw_sweep(canvas, {inner.x, sweeps + 32.0f, inner.w, 30.0f}, slots, strip.strip,
                       parameter_in(reading, strip.stereo ? "width" : "delay"),
                       strip.stereo ? "Width" : "Delay", false);

            const float flags = rect.y + rect.h - 34.0f;
            const bool microphone = strip.microphone.has_value();
            const float level_end = far_row ? flags - 30.0f : flags - 6.0f;
            const float level_top = sweeps + 76.0f;
            draw_level(canvas, {inner.x, level_top, inner.w, level_end - level_top}, slots,
                       strip.strip, color, reading);

            const std::optional<SlotId> inverter =
                microphone ? strip.microphone
                : strip.stereo ? std::nullopt : std::optional<SlotId>(strip.strip);
            const int buttons = (strip.power.has_value() ? 1 : 0) +
                                (strip.flags.has_value() ? 2 : 0) + (inverter.has_value() ? 1 : 0);
            const float row_width = static_cast<float>(buttons) * K_BUTTON_STEP - 3.0f;
            const float row_start = rect.centre().x - 0.5f * row_width;
            float x = row_start;
            if (strip.power.has_value())
            {
                draw_power(own, {x, flags}, *strip.power, reading.on, "this strip", edits);
                x += K_BUTTON_STEP;
            }
            if (strip.flags.has_value())
            {
                draw_mute_and_solo(canvas, {x, flags}, slots, *strip.flags, "this strip");
                x += 2.0f * K_BUTTON_STEP;
            }
            if (inverter.has_value())
            {
                draw_flag(canvas, {x, flags, K_BUTTON, K_BUTTON}, slots, *inverter, "polarity",
                          "\xC3\x98", colors.other_cable, "Turn the polarity over");
            }
            if (microphone)
            {
                const float row = flags - 28.0f;
                edits.rewire = draw_flag(canvas, {row_start, row, x - row_start - 3.0f, K_BUTTON},
                                         slots, *strip.microphone, "room", "Far",
                                         colors.first_cable,
                                         "Send it to the room's strip for far microphones") ||
                               edits.rewire;
                ImGui::PushID(static_cast<int>(*strip.microphone));
                if (icon_button(canvas, "remove", {x, row, K_BUTTON, K_BUTTON}, Icon::Close, false,
                                "Take the microphone out of the room"))
                {
                    edits.removed = *strip.microphone;
                }
                ImGui::PopID();
            }
        }

        /// @brief Draws a group's name, and its power, mute and solo where it has them.
        /// @param rect Spans the group's strips.
        void draw_group_header(const Canvas& canvas, const Rect& rect, SlotSettings& slots,
                               const MixerGroup& group, bool on, StripEdits& edits)
        {
            const GroupRow& row = K_GROUPS[static_cast<std::size_t>(group.kind)];
            const std::string name =
                row.is_numbered ? std::string(row.name) + " " + std::to_string(group.room + 1)
                                : row.name;
            const Canvas front = canvas.faded(on ? 1.0f : K_OFF_OPACITY);
            const int buttons =
                (group.power.has_value() ? 1 : 0) + (group.flags.has_value() ? 2 : 0);
            float x = rect.x + rect.w - static_cast<float>(buttons) * K_BUTTON_STEP + 3.0f;
            front.text_within({rect.x, rect.centre().y}, x - 6.0f - rect.x, name,
                              {FontFace::Condensed, 16.0f, palette().dim});
            const float top = rect.centre().y - 0.5f * K_BUTTON - 1.0f;
            if (group.power.has_value())
            {
                draw_power(canvas, {x, top}, *group.power, on,
                           row.whole, edits);
                x += K_BUTTON_STEP;
            }
            if (group.flags.has_value())
            {
                draw_mute_and_solo(front, {x, top}, slots, *group.flags, row.sound);
            }
        }

        /// @brief Adds the width of every strip and gap at a strip width.
        float width_of(const std::vector<MixerGroup>& groups, float strip)
        {
            float width = -K_GROUP_GAP;
            for (const MixerGroup& group : groups)
            {
                const auto count = static_cast<float>(group.strips.size());
                width += K_GROUP_GAP + count * strip + (count - 1.0f) * K_GAP;
            }
            return width;
        }

        /// @brief Reports whether the slot behind a power is on; what has no power always is.
        bool is_on(const MixerDesk& desk, const std::optional<SlotId>& power)
        {
            return !power.has_value() || !desk.is_switched_off(*power);
        }

        /// @brief Draws the bar with the mixer's name and the way back.
        void draw_bar(const Canvas& canvas, Vec2 size, Page& page)
        {
            const Palette& colors = palette();
            const float top = size.y - K_GEAR_BAR_HEIGHT;
            canvas.fill({0.0f, top, size.x, K_GEAR_BAR_HEIGHT}, colors.bar);
            canvas.fill({0.0f, top, size.x, 1.0f}, colors.edge);
            canvas.text({0.5f * size.x, top + 0.5f * K_GEAR_BAR_HEIGHT}, "Mixer",
                        {FontFace::Condensed, 18.0f, colors.ink, Align::Centre});
            if (icon_button(canvas, "gear", {size.x - 60.0f, top + 7.0f, 46.0f, 38.0f},
                            Icon::Close, false, "Back to the gear"))
            {
                page = Page::Gear;
            }
        }
    } // namespace

    MixerView::MixerView(const SushiDSP::NodeCatalogue& catalogue) : catalogue_(catalogue)
    {

    }

    void MixerView::draw(const Canvas& canvas, Vec2 size, SlotSettings& slots, MixerDesk& desk,
                         Page& page)
    {
        const Palette& colors = palette();
        const float height = size.y - K_GEAR_BAR_HEIGHT;
        canvas.fill({0.0f, 0.0f, size.x, height}, colors.panel);
        ImGui::PushID("mixer");
        const std::vector<MixerGroup> groups = desk.strips();
        if (groups.empty())
        {
            canvas.text({0.5f * size.x, 0.5f * height}, "Put an amplifier in the chain first.",
                        {FontFace::Condensed, 23.0f, colors.dim, Align::Centre});
        }
        else
        {
            constexpr float K_SIDE = 16.0f;
            std::size_t strips = 0;
            bool far_row = false;
            for (const MixerGroup& group : groups)
            {
                strips += group.strips.size();
                far_row = far_row || std::any_of(group.strips.begin(), group.strips.end(),
                                                 [](const MixerStrip& entry)
                                                 {
                                                     return entry.microphone.has_value();
                                                 });
            }
            const float left = size.x - 2.0f * K_SIDE - width_of(groups, 0.0f);
            const float strip =
                std::clamp(left / static_cast<float>(std::max<std::size_t>(strips, 1)), K_NARROW,
                           K_WIDE);
            const float content = width_of(groups, strip) + 2.0f * K_SIDE;
            StripEdits edits;
            {
                const Region region(canvas, "strips", {0.0f, 0.0f, size.x, height},
                                    {content > size.x ? content : 0.0f, 0.0f});
                const Canvas& own = region.canvas();
                float x = content > size.x ? K_SIDE : 0.5f * (size.x - content) + K_SIDE;
                const float bottom = height - (content > size.x ? 20.0f : 12.0f);
                for (const MixerGroup& group : groups)
                {
                    const float start = x;
                    const bool on = is_on(desk, group.power);
                    const Canvas front = own.faded(on ? 1.0f : K_OFF_OPACITY);
                    for (const MixerStrip& entry : group.strips)
                    {
                        const StripReading reading{
                            catalogue_.find(slots.descriptor_id(entry.strip).c_str()),
                            levels_[entry.strip].update(desk.take_strip_peak(entry.strip)),
                            is_on(desk, entry.power)};
                        draw_strip(front, {x, K_HEADING, strip, bottom - K_HEADING}, slots, entry,
                                   reading, far_row, edits);
                        x += strip + K_GAP;
                    }
                    const float width = x - K_GAP - start;
                    draw_group_header(own, {start, 0.0f, width, K_HEADING + 4.0f}, slots, group, on,
                                      edits);
                    own.fill({start, K_HEADING - 3.0f, width, 1.0f}, colors.edge);
                    x += K_GROUP_GAP - K_GAP;
                }
            }
            if (edits.removed.has_value())
            {
                desk.remove_microphone(*edits.removed);
            }
            else if (edits.switched.has_value())
            {
                desk.set_switched_off(*edits.switched, !desk.is_switched_off(*edits.switched));
            }
            else if (edits.rewire)
            {
                desk.rewire();
            }
        }
        draw_bar(canvas, size, page);
        ImGui::PopID();
    }
} // namespace ui
