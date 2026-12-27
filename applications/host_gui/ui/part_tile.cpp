/**************************************************************************/
/* part_tile.cpp                                                          */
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
 * @file part_tile.cpp
 * @brief Implements the control of one part inside a piece of gear.
 * @author Mustafa Garip
 */

#include "ui/part_tile.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>

#include <imgui.h>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::Part;
        using SushiDSP::PartKind;
        using SushiDSP::PartValues;

        constexpr float K_RADIUS = 13.0f;
        constexpr float K_TEXT_X = 42.0f;

        /// @brief Holds a power of a thousand with its letter.
        struct Prefix
        {
                double size;      ///< Holds the power.
                const char* word; ///< Holds the letter.
        };

        /// @brief Writes a number with three digits and the letter of its size.
        std::string engineering(double value, const char* unit)
        {
            constexpr Prefix K_PREFIXES[] = {{1.0e6, "M"},  {1.0e3, "k"},  {1.0, ""},
                                             {1.0e-3, "m"}, {1.0e-6, "u"}, {1.0e-9, "n"}};
            Prefix chosen{1.0e-12, "p"};
            for (const Prefix& prefix : K_PREFIXES)
            {
                // 999.5 of a size would round to 1000 of it.
                if (std::fabs(value) >= 0.9995 * prefix.size)
                {
                    chosen = prefix;
                    break;
                }
            }
            char text[40];
            const bool spaced = unit[0] != '\0';
            std::snprintf(text, sizeof(text), "%.3g%s%s%s", value / chosen.size, spaced ? " " : "",
                          chosen.word, unit);
            return text;
        }

        /// @brief Returns where a part stands now.
        float value_of(const Part& part, const PartValues& values)
        {
            const float drawn =
                part.kind == PartKind::Choice ? static_cast<float>(part.stock) : 1.0f;
            const auto held = values.find(part.id);
            return held == values.end() ? drawn
                                        : std::clamp(held->second, part.lowest, part.highest);
        }

        /// @brief Keeps a value, or forgets the part when it is the drawing's again.
        void keep(const Part& part, PartValues& values, float value)
        {
            const float drawn =
                part.kind == PartKind::Choice ? static_cast<float>(part.stock) : 1.0f;
            if (value == drawn)
            {
                values.erase(part.id);
            }
            else
            {
                values[part.id] = value;
            }
        }

        /// @brief Draws the menu of a choice while it is open.
        bool draw_choices(const Part& part, PartValues& values, float value)
        {
            if (!ImGui::BeginPopup("choices"))
            {
                return false;
            }
            bool changed = false;
            for (std::size_t step = 0; step < part.choices.size(); ++step)
            {
                const float place = static_cast<float>(step);
                const bool is_drawn = place == static_cast<float>(part.stock);
                if (ImGui::MenuItem(part.choices[step].c_str(), is_drawn ? "stock" : nullptr,
                                    place == value) &&
                    place != value)
                {
                    keep(part, values, place);
                    changed = true;
                }
            }
            ImGui::EndPopup();
            return changed;
        }
    } // namespace

    std::string part_text(const Part& part, float value)
    {
        const double shown = part.stock * static_cast<double>(value);
        switch (part.kind)
        {
        case PartKind::Choice:
        {
            const auto place = static_cast<std::size_t>(std::max(0.0f, value) + 0.5f);
            return place < part.choices.size() ? part.choices[place] : std::string();
        }
        case PartKind::Capacitor:
            return engineering(shown, "F");
        case PartKind::Inductor:
            return engineering(shown, "H");
        case PartKind::Voltage:
            return engineering(shown, "V");
        case PartKind::Frequency:
            return engineering(shown, "Hz");
        case PartKind::Resistor:
        case PartKind::Potentiometer:
            return engineering(shown, "");
        case PartKind::Amount:
            break;
        }
        char text[40];
        std::snprintf(text, sizeof(text), "%.3g", shown);
        return text;
    }

    bool part_tile(const Canvas& canvas, const Part& part, PartValues& values)
    {
        const Palette& colors = palette();
        const bool is_changed = values.count(part.id) != 0;
        float value = value_of(part, values);
        const float room = K_PART_TILE.x - K_TEXT_X - 6.0f;
        ImGui::PushID(part.id.c_str());
        bool changed = false;
        if (part.kind == PartKind::Choice)
        {
            const Rect box{4.0f, 4.0f, K_PART_TILE.x - 10.0f, K_PART_TILE.y - 8.0f};
            const Press press = press_area(canvas, "choice", box);
            canvas.fill(box, press.hovered ? colors.button : colors.well, 4.0f);
            draw_icon(canvas, Icon::Down, {22.0f, box.centre().y}, colors.dim);
            tip("Choose another one");
            if (press.clicked)
            {
                ImGui::OpenPopup("choices");
            }
            changed = draw_choices(part, values, value);
        }
        else
        {
            const SushiDSP::ParameterDescriptor ratio{part.id.c_str(),
                                                      part.label.c_str(),
                                                      part.lowest,
                                                      part.highest,
                                                      1.0f,
                                                      SushiDSP::ParamKind::Logarithmic,
                                                      "x the drawing"};
            changed = knob(canvas, "value", {22.0f, 0.5f * K_PART_TILE.y}, K_RADIUS,
                           panel_knob_skin(), ratio, value);
            if (changed)
            {
                keep(part, values, value);
            }
        }
        canvas.text_within({K_TEXT_X, 15.0f}, room, part.label,
                           {FontFace::Condensed, 13.0f, colors.dim});
        canvas.text_within({K_TEXT_X, 32.0f}, room, part_text(part, value_of(part, values)),
                           {FontFace::Regular, 14.5f, is_changed ? colors.accent : colors.ink});
        ImGui::PopID();
        return changed;
    }
} // namespace ui
