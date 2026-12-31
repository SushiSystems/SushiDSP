/**************************************************************************/
/* response_row.cpp                                                       */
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
 * @file response_row.cpp
 * @brief Implements the controls of a cabinet's responses.
 * @author Mustafa Garip
 */

#include "ui/response_row.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>

#include <imgui.h>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "file_name.hpp"
#include "ui/cabinet_curves.hpp"
#include "ui/drag_payload.hpp"
#include "ui/setting_knob.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::CabinetDesign;
        using SushiDSP::CabinetResponse;
        using SushiDSP::ComputedMicrophone;
        using SushiDSP::ParamKind;

        constexpr float K_NAME_X = 34.0f;
        constexpr float K_SWITCHES_X = 250.0f;
        constexpr float K_KNOBS_X = 366.0f;
        constexpr float K_ARROWS = 44.0f;

        constexpr SushiDSP::ParameterDescriptor K_LEVEL{
            "level", "Level", -40.0f, 12.0f, 0.0f, ParamKind::Decibel, "dB"};
        constexpr SushiDSP::ParameterDescriptor K_LOW_CUT{
            "low_cut", "Low cut", 20.0f, 1000.0f, 20.0f, ParamKind::Logarithmic, "Hz"};
        constexpr SushiDSP::ParameterDescriptor K_HIGH_CUT{
            "high_cut", "High cut", 1000.0f, 20000.0f, 20000.0f, ParamKind::Logarithmic, "Hz"};

        constexpr std::array<SettingKnob<CabinetResponse>, 7> K_RESPONSE_KNOBS{{
            {K_LEVEL, &CabinetResponse::level_db, false},
            {{"delay", "Delay", 0.0f, CabinetResponse::K_LONGEST_DELAY_MS, 0.0f, ParamKind::Linear,
              "ms"},
             &CabinetResponse::delay_ms,
             false},
            {{"start", "Start", 0.0f, CabinetResponse::K_LATEST_START_MS, 0.0f, ParamKind::Linear,
              "ms"},
             &CabinetResponse::start_ms,
             false},
            {{"length", "Length", CabinetResponse::K_SHORTEST_MS, CabinetResponse::K_LONGEST_MS,
              CabinetResponse::K_LONGEST_MS, ParamKind::Logarithmic, "ms"},
             &CabinetResponse::length_ms,
             false},
            {{"fade", "Fade", 0.0f, CabinetResponse::K_LONGEST_FADE_MS, 5.0f, ParamKind::Linear,
              "ms"},
             &CabinetResponse::fade_ms,
             false},
            {K_LOW_CUT, &CabinetResponse::low_cut_hz, true},
            {K_HIGH_CUT, &CabinetResponse::high_cut_hz, true},
        }};

        constexpr std::array<SettingKnob<CabinetDesign>, 3> K_WHOLE_KNOBS{{
            {K_LOW_CUT, &CabinetDesign::low_cut_hz, true},
            {K_HIGH_CUT, &CabinetDesign::high_cut_hz, true},
            {K_LEVEL, &CabinetDesign::level_db, false},
        }};

        /// @brief Returns the middle of a response's knob.
        float knob_x(float width, std::size_t knob)
        {
            const float step =
                (width - K_KNOBS_X - K_ARROWS) / static_cast<float>(K_RESPONSE_KNOBS.size());
            return K_KNOBS_X + step * (static_cast<float>(knob) + 0.5f);
        }

        /// @brief Returns a switch's color while it is on.
        std::optional<Color> lit(bool on, Color color)
        {
            return on ? std::optional<Color>(color) : std::nullopt;
        }

        /// @brief Draws mute, solo and polarity.
        bool draw_switches(const Canvas& canvas, CabinetResponse& response)
        {
            constexpr float K_WIDTH = 30.0f;
            const Palette& colors = palette();
            struct Switch
            {
                    const char* label;
                    bool& on;
                    Color color;
                    const char* help;
            };
            const std::array<Switch, 3> switches{{
                {"M", response.muted, colors.refusal, "Leave this response out"},
                {"S", response.soloed, colors.accent, "Leave the others out"},
                {"+/-", response.inverted, colors.first_cable, "Turn the polarity around"},
            }};
            bool changed = false;
            float x = K_SWITCHES_X;
            for (const Switch& entry : switches)
            {
                if (text_button(canvas, entry.label, {x, 11.0f, K_WIDTH, 26.0f}, entry.label,
                                lit(entry.on, entry.color), entry.help))
                {
                    entry.on = !entry.on;
                    changed = true;
                }
                x += K_WIDTH + 4.0f;
            }
            return changed;
        }

        /// @brief Says in a line where a computed response is heard.
        std::string heard_from(const ComputedMicrophone& microphone)
        {
            std::array<char, 96> text{};
            std::snprintf(text.data(), text.size(), "Cone %u, %.0f mm %s", microphone.speaker + 1u,
                          static_cast<double>(microphone.distance_mm),
                          microphone.behind ? "behind" : "in front");
            return text.data();
        }

        /// @brief Draws a slider in a menu.
        bool draw_slider(const char* label, float& value, float low, float high, const char* form)
        {
            return ImGui::SliderFloat(label, &value, low, high, form, ImGuiSliderFlags_AlwaysClamp);
        }

        /// @brief Draws the way from the cabinet: from the baffle, or as a negative one from the back.
        bool draw_distance(ComputedMicrophone& microphone)
        {
            constexpr float K_FAR = ComputedMicrophone::K_FARTHEST_MM;
            float way = microphone.behind ? -microphone.distance_mm : microphone.distance_mm;
            const char* const form = microphone.behind ? "%.0f mm, behind" : "%.0f mm";
            if (!draw_slider("Distance", way, -K_FAR, K_FAR, form))
            {
                return false;
            }
            microphone.behind = way < 0.0f;
            microphone.distance_mm = std::max(std::fabs(way), ComputedMicrophone::K_NEAREST_MM);
            return true;
        }

        /// @brief Draws where a computed response is heard from and with what.
        /// @param speakers How many speakers the cabinet has.
        bool draw_microphone(ComputedMicrophone& microphone, std::size_t speakers)
        {
            constexpr std::array<const char*, SushiDSP::K_CAPSULE_KIND_COUNT> K_CAPSULES{
                "Omni", "Cardioid", "Figure of eight"};
            bool changed = false;
            int speaker = static_cast<int>(microphone.speaker) + 1;
            if (speakers > 1 && ImGui::SliderInt("Speaker", &speaker, 1, static_cast<int>(speakers),
                                                 "%d", ImGuiSliderFlags_AlwaysClamp))
            {
                microphone.speaker = static_cast<std::uint32_t>(speaker - 1);
                changed = true;
            }
            changed = draw_distance(microphone) || changed;
            changed = draw_slider("Off the middle", microphone.offset_mm,
                                  -ComputedMicrophone::K_WIDEST_OFFSET_MM,
                                  ComputedMicrophone::K_WIDEST_OFFSET_MM, "%.0f mm") ||
                      changed;
            changed =
                draw_slider("Turned", microphone.angle_deg, -ComputedMicrophone::K_WIDEST_ANGLE_DEG,
                            ComputedMicrophone::K_WIDEST_ANGLE_DEG, "%.0f deg") ||
                changed;
            int capsule = static_cast<int>(microphone.capsule);
            if (ImGui::Combo("Capsule", &capsule, K_CAPSULES.data(),
                             static_cast<int>(K_CAPSULES.size())))
            {
                microphone.capsule = static_cast<SushiDSP::CapsuleKind>(capsule);
                changed = true;
            }
            ImGui::Separator();
            return changed;
        }

        /// @brief Draws the menu of a response while it is open.
        /// @param speakers How many speakers the cabinet has.
        void draw_menu(CabinetResponse& response, std::size_t speakers, RowEdit& edit)
        {
            if (!ImGui::BeginPopup("response_menu"))
            {
                return;
            }
            std::array<char, 120> name{};
            std::strncpy(name.data(), response.name.c_str(), name.size() - 1);
            if (ImGui::InputText("Name", name.data(), name.size()))
            {
                response.name = name.data();
                edit.changed = true;
            }
            if (response.is_computed())
            {
                edit.changed = draw_microphone(*response.microphone, speakers) || edit.changed;
            }
            else if (response.microphone.has_value() &&
                     ImGui::MenuItem("Back to the computed response"))
            {
                response.name = SushiDSP::computed_response(*response.microphone).name;
                response.file.clear();
                response.hash.clear();
                edit.changed = true;
            }
            struct Entry
            {
                    const char* label;
                    ResponseAction action;
            };
            const std::array<Entry, 3> entries{
                {{"Copy", ResponseAction::Copy},
                 {response.is_computed() ? "Play a file instead..." : "Replace the file...",
                  ResponseAction::Replace},
                 {"Remove", ResponseAction::Remove}}};
            for (const Entry& entry : entries)
            {
                if (ImGui::MenuItem(entry.label))
                {
                    edit.action = entry.action;
                }
            }
            ImGui::EndPopup();
        }

        /// @brief Draws the response's number and name, which open its menu.
        void draw_name(const Canvas& canvas, std::size_t index, bool missing,
                       const CabinetResponse& response, RowEdit& edit)
        {
            const Palette& colors = palette();
            canvas.fill({10.0f, 8.0f, 5.0f, 32.0f}, response_color(index), 2.0f);
            canvas.text({22.0f, 18.0f}, std::to_string(index + 1),
                        {FontFace::Condensed, 14.0f, colors.dim});
            const float room = K_SWITCHES_X - K_NAME_X - 10.0f;
            const std::string name =
                response.name.empty() ? file_stem_of(response.file) : response.name;
            canvas.text_within({K_NAME_X, 18.0f}, room, name,
                               {FontFace::Regular, 15.0f, colors.ink});
            const bool computed = response.is_computed();
            const std::string source =
                computed ? heard_from(*response.microphone) : file_name_of(response.file);
            canvas.text_within({K_NAME_X, 35.0f}, room, missing ? "The file is not there" : source,
                               {FontFace::Condensed, 12.0f, missing ? colors.refusal : colors.dim});
            const Press press =
                press_area(canvas, "name", {8.0f, 4.0f, K_SWITCHES_X - 14.0f, 42.0f});
            if (const std::optional<Canvas> ghost =
                    offer_payload(canvas, K_RESPONSE_PAYLOAD, index))
            {
                ghost->fill({10.0f, -14.0f, 200.0f, 28.0f}, colors.bar, 4.0f);
                ghost->fill({10.0f, -14.0f, 5.0f, 28.0f}, response_color(index), 2.0f);
                ghost->text_within({24.0f, 0.0f}, 178.0f, name,
                                   {FontFace::Regular, 15.0f, colors.ink});
            }
            tip(missing ? "Click to look for the file, drag to put it elsewhere"
                        : (computed ? "Computed: " + source : response.file) +
                              "\nClick for its menu, drag to put it elsewhere");
            if (press.clicked && missing)
            {
                edit.action = ResponseAction::Replace;
            }
            else if (press.clicked || press.menu)
            {
                ImGui::OpenPopup("response_menu");
            }
        }
    } // namespace

    void draw_response_heads(const Canvas& canvas, float width)
    {
        for (std::size_t index = 0; index < K_RESPONSE_KNOBS.size(); ++index)
        {
            canvas.text({knob_x(width, index), 9.0f}, K_RESPONSE_KNOBS[index].param.label,
                        {FontFace::Condensed, 13.0f, palette().dim, Align::Centre});
        }
    }

    RowEdit draw_response_row(const Canvas& canvas, float width, std::size_t index, bool missing,
                              std::size_t speakers, CabinetResponse& response)
    {
        constexpr float K_CENTIMETRES_PER_MS = 34.3f;
        constexpr std::size_t K_DELAY = 1;

        RowEdit edit;
        ImGui::PushID(static_cast<int>(index));
        canvas.fill({4.0f, 1.0f, width - 8.0f, K_RESPONSE_ROW_HEIGHT - 3.0f}, palette().panel,
                    4.0f);
        draw_name(canvas, index, missing, response, edit);
        draw_menu(response, speakers, edit);
        edit.changed = draw_switches(canvas, response) || edit.changed;
        for (std::size_t place = 0; place < K_RESPONSE_KNOBS.size(); ++place)
        {
            const Vec2 centre{knob_x(width, place), 17.0f};
            edit.changed =
                turn_setting(canvas, centre, K_RESPONSE_KNOBS[place], response) || edit.changed;
            if (place == K_DELAY && ImGui::IsItemHovered())
            {
                ImGui::SetTooltip("As if the microphone stood %.1f cm further away",
                                  static_cast<double>(response.delay_ms * K_CENTIMETRES_PER_MS));
            }
        }
        const int step = step_buttons(canvas, "order", {width - 38.0f, 8.0f, 24.0f, 32.0f},
                                      "Move the response up or down");
        if (step != 0)
        {
            edit.action = step < 0 ? ResponseAction::MoveUp : ResponseAction::MoveDown;
        }
        ImGui::PopID();
        return edit;
    }

    bool draw_whole_row(const Canvas& canvas, float width, CabinetDesign& design)
    {
        constexpr float K_STEP = 124.0f;
        constexpr float K_MIDDLE = 0.5f * K_WHOLE_ROW_HEIGHT;
        // A knob and the value under it stand in the middle of the bar as one block.
        constexpr float K_BLOCK = 1.33f * K_SETTING_KNOB_RADIUS + K_SETTING_VALUE_DROP + 6.0f;
        constexpr float K_KNOB_Y = K_MIDDLE - 0.5f * K_BLOCK + 1.33f * K_SETTING_KNOB_RADIUS;
        const Palette& colors = palette();
        canvas.fill({0.0f, 0.0f, width, K_WHOLE_ROW_HEIGHT}, colors.bar);
        canvas.fill({0.0f, 0.0f, width, 1.0f}, colors.edge);
        canvas.text({14.0f, K_MIDDLE}, "The whole cabinet", {FontFace::Regular, 15.0f, colors.ink});
        bool changed = false;
        ImGui::PushID("whole");
        float x = width - K_STEP * static_cast<float>(K_WHOLE_KNOBS.size()) + 86.0f;
        for (const SettingKnob<CabinetDesign>& tied : K_WHOLE_KNOBS)
        {
            canvas.text({x - 26.0f, K_MIDDLE}, tied.param.label,
                        {FontFace::Condensed, 14.0f, colors.dim, Align::Right});
            changed = turn_setting(canvas, {x, K_KNOB_Y}, tied, design) || changed;
            x += K_STEP;
        }
        ImGui::PopID();
        return changed;
    }
} // namespace ui
