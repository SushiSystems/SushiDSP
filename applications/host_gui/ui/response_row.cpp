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

#include <array>
#include <cstring>
#include <optional>
#include <string>

#include <imgui.h>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "file_name.hpp"
#include "ui/cabinet_curves.hpp"
#include "ui/drag_payload.hpp"
#include "ui/number_entry.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::CabinetDesign;
        using SushiDSP::CabinetResponse;
        using SushiDSP::ParamKind;

        constexpr float K_NAME_X = 34.0f;
        constexpr float K_SWITCHES_X = 250.0f;
        constexpr float K_KNOBS_X = 366.0f;
        constexpr float K_ARROWS = 44.0f;
        constexpr float K_KNOB_RADIUS = 12.0f;

        /// @brief Holds how far under a knob's middle its value is written.
        constexpr float K_VALUE_DROP = 21.0f;

        constexpr SushiDSP::ParameterDescriptor K_LEVEL{
            "level", "Level", -40.0f, 12.0f, 0.0f, ParamKind::Decibel, "dB"};
        constexpr SushiDSP::ParameterDescriptor K_LOW_CUT{
            "low_cut", "Low cut", 20.0f, 1000.0f, 20.0f, ParamKind::Logarithmic, "Hz"};
        constexpr SushiDSP::ParameterDescriptor K_HIGH_CUT{
            "high_cut", "High cut", 1000.0f, 20000.0f, 20000.0f, ParamKind::Logarithmic, "Hz"};

        /// @brief Ties a knob to a setting of its owner.
        template <typename Owner> struct SettingKnob
        {
                SushiDSP::ParameterDescriptor param; ///< Describes the knob.
                float Owner::* setting;              ///< Holds what it turns.
                bool cuts; ///< Marks a cut, whose setting is 0 while the knob is at rest.
        };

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

        /// @brief Draws a knob with its value under it and turns the setting it is tied to.
        template <typename Owner>
        bool turn_setting(const Canvas& canvas, Vec2 centre, const SettingKnob<Owner>& tied,
                          Owner& owner)
        {
            float& setting = owner.*tied.setting;
            float value = tied.cuts && setting <= 0.0f ? tied.param.default_value : setting;
            const bool open = tied.cuts && value == tied.param.default_value;
            ImGui::PushID(tied.param.id);
            bool changed =
                value_reading(canvas, "number", {centre.x, centre.y + K_VALUE_DROP},
                              open ? "off" : value_text(tied.param, value),
                              {FontFace::Condensed, 12.0f, palette().dim, Align::Centre},
                              tied.param, value);
            // The knob comes last, for the row asks whether the last item is hovered.
            changed = knob(canvas, "knob", centre, K_KNOB_RADIUS, panel_knob_skin(), tied.param,
                           value) ||
                      changed;
            ImGui::PopID();
            if (changed)
            {
                setting = tied.cuts && value == tied.param.default_value ? 0.0f : value;
            }
            return changed;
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

        /// @brief Draws the menu of a response while it is open.
        void draw_menu(CabinetResponse& response, RowEdit& edit)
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
            struct Entry
            {
                    const char* label;
                    ResponseAction action;
            };
            constexpr std::array<Entry, 3> K_ENTRIES{
                {{"Copy", ResponseAction::Copy},
                 {"Replace the file...", ResponseAction::Replace},
                 {"Remove", ResponseAction::Remove}}};
            for (const Entry& entry : K_ENTRIES)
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
            canvas.text_within({K_NAME_X, 35.0f}, room,
                               missing ? "The file is not there" : file_name_of(response.file),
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
                        : response.file + "\nClick for its menu, drag to put it elsewhere");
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
                              CabinetResponse& response)
    {
        constexpr float K_CENTIMETRES_PER_MS = 34.3f;
        constexpr std::size_t K_DELAY = 1;

        RowEdit edit;
        ImGui::PushID(static_cast<int>(index));
        canvas.fill({4.0f, 1.0f, width - 8.0f, K_RESPONSE_ROW_HEIGHT - 3.0f}, palette().panel,
                    4.0f);
        draw_name(canvas, index, missing, response, edit);
        draw_menu(response, edit);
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
        constexpr float K_BLOCK = 1.33f * K_KNOB_RADIUS + K_VALUE_DROP + 6.0f;
        constexpr float K_KNOB_Y = K_MIDDLE - 0.5f * K_BLOCK + 1.33f * K_KNOB_RADIUS;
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
