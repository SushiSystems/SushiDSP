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
#include <optional>
#include <string>

#include <imgui.h>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "ui/number_entry.hpp"
#include "ui/number_text.hpp"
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

        /// @brief Holds the width the words of a tile are cut to.
        constexpr float K_TEXT_WIDTH = K_PART_TILE.x - K_TEXT_X - 6.0f;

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

        /// @brief Shows one sort of part and lets it be changed.
        class PartFace
        {
            public:
                virtual ~PartFace() = default;

                /// @brief Returns the value that stands for the drawing's own.
                virtual float drawn(const Part& part) const = 0;

                /// @brief Writes a value as the tile shows it.
                virtual std::string text(const Part& part, float value) const = 0;

                /// @brief Reads a typed text as a value, or returns nothing when it is none.
                virtual std::optional<float> typed(const Part& part,
                                                   const std::string& text) const = 0;

                /// @brief Draws what the pointer works the part with.
                /// @return True on the frames the value changed.
                virtual bool work(const Canvas& canvas, const Part& part,
                                  PartValues& values) const = 0;

                /// @brief Draws the value under the name.
                /// @return True on the frames the value changed.
                virtual bool write(const Canvas& canvas, const Part& part, PartValues& values,
                                   const TextStyle& style) const = 0;

                /// @brief Returns where a part stands now.
                float value_of(const Part& part, const PartValues& values) const
                {
                    const auto held = values.find(part.id);
                    return held == values.end()
                               ? drawn(part)
                               : std::clamp(held->second, part.lowest, part.highest);
                }

            protected:
                /// @brief Keeps a value, or forgets the part when it is the drawing's again.
                void keep(const Part& part, PartValues& values, float value) const
                {
                    if (value == drawn(part))
                    {
                        values.erase(part.id);
                    }
                    else
                    {
                        values[part.id] = value;
                    }
                }
        };

        /// @brief Shows a part that is a number: a knob over the drawing's value.
        class MeasuredFace final : public PartFace
        {
            public:
                /// @param unit The unit, or "" for none.
                /// @param has_prefix True when a letter for thousands stands before the unit.
                MeasuredFace(const char* unit, bool has_prefix) noexcept
                    : unit_(unit), has_prefix_(has_prefix)
                {

                }

                float drawn(const Part&) const override
                {
                    return 1.0f;
                }

                std::string text(const Part& part, float value) const override
                {
                    const double shown = part.stock * static_cast<double>(value);
                    if (has_prefix_)
                    {
                        return engineering(shown, unit_);
                    }
                    char text[40];
                    std::snprintf(text, sizeof(text), "%.3g", shown);
                    return text;
                }

                std::optional<float> typed(const Part& part,
                                           const std::string& text) const override
                {
                    const std::optional<double> number = number_in(text, unit_);
                    if (!number.has_value() || part.stock == 0.0)
                    {
                        return std::nullopt;
                    }
                    return static_cast<float>(std::clamp(*number / part.stock,
                                                         static_cast<double>(part.lowest),
                                                         static_cast<double>(part.highest)));
                }

                bool work(const Canvas& canvas, const Part& part,
                          PartValues& values) const override
                {
                    const SushiDSP::ParameterDescriptor ratio{part.id.c_str(),
                                                              part.label.c_str(),
                                                              part.lowest,
                                                              part.highest,
                                                              1.0f,
                                                              SushiDSP::ParamKind::Logarithmic,
                                                              "x the drawing"};
                    float value = value_of(part, values);
                    const bool changed = knob(canvas, "value", {22.0f, 0.5f * K_PART_TILE.y},
                                              K_RADIUS, panel_knob_skin(), ratio, value);
                    if (changed)
                    {
                        keep(part, values, value);
                    }
                    return changed;
                }

                bool write(const Canvas& canvas, const Part& part, PartValues& values,
                           const TextStyle& style) const override
                {
                    const std::string shown = text(part, value_of(part, values));
                    const bool opens =
                        number_label(canvas, "number", {K_TEXT_X, 32.0f}, shown, style);
                    if (!number_is_asked("type", opens))
                    {
                        return false;
                    }
                    const auto take = [this, &part, &values](const std::string& entered)
                    {
                        const std::optional<float> ratio = typed(part, entered);
                        if (ratio.has_value())
                        {
                            keep(part, values, *ratio);
                        }
                        return ratio.has_value();
                    };
                    return ask_number("type", {part.label, shown,
                                               text(part, part.lowest) + " to " +
                                                   text(part, part.highest),
                                               take});
                }

            private:
                const char* unit_;
                bool has_prefix_;
        };

        /// @brief Shows a part that is one of a list: a button that opens it.
        class ChoiceFace final : public PartFace
        {
            public:
                float drawn(const Part& part) const override
                {
                    return static_cast<float>(part.stock);
                }

                std::string text(const Part& part, float value) const override
                {
                    const auto place = static_cast<std::size_t>(std::max(0.0f, value) + 0.5f);
                    return place < part.choices.size() ? part.choices[place] : std::string();
                }

                std::optional<float> typed(const Part&, const std::string&) const override
                {
                    return std::nullopt;
                }

                bool work(const Canvas& canvas, const Part& part,
                          PartValues& values) const override
                {
                    const Rect box{4.0f, 4.0f, K_PART_TILE.x - 10.0f, K_PART_TILE.y - 8.0f};
                    const Press press = press_area(canvas, "choice", box);
                    canvas.fill(box, press.hovered ? palette().button : palette().well, 4.0f);
                    draw_icon(canvas, Icon::Down, {22.0f, box.centre().y}, palette().dim);
                    tip("Choose another one");
                    if (press.clicked)
                    {
                        ImGui::OpenPopup("choices");
                    }
                    return draw_choices(part, values);
                }

                bool write(const Canvas& canvas, const Part& part, PartValues& values,
                           const TextStyle& style) const override
                {
                    canvas.text_within({K_TEXT_X, 32.0f}, K_TEXT_WIDTH,
                                       text(part, value_of(part, values)), style);
                    return false;
                }

            private:
                /// @brief Draws the menu of the list while it is open.
                bool draw_choices(const Part& part, PartValues& values) const
                {
                    if (!ImGui::BeginPopup("choices"))
                    {
                        return false;
                    }
                    const float value = value_of(part, values);
                    bool changed = false;
                    for (std::size_t step = 0; step < part.choices.size(); ++step)
                    {
                        const float place = static_cast<float>(step);
                        const bool is_drawn = place == drawn(part);
                        if (ImGui::MenuItem(part.choices[step].c_str(),
                                            is_drawn ? "stock" : nullptr, place == value) &&
                            place != value)
                        {
                            keep(part, values, place);
                            changed = true;
                        }
                    }
                    ImGui::EndPopup();
                    return changed;
                }
        };

        /// @brief Returns the face of a kind of part.
        const PartFace& face_of(PartKind kind)
        {
            static const MeasuredFace K_PLAIN("", true), K_FARADS("F", true), K_HENRIES("H", true),
                K_VOLTS("V", true), K_HERTZ("Hz", true), K_AMOUNT("", false);
            static const ChoiceFace K_CHOICE;
            switch (kind)
            {
            case PartKind::Capacitor:
                return K_FARADS;
            case PartKind::Inductor:
                return K_HENRIES;
            case PartKind::Voltage:
                return K_VOLTS;
            case PartKind::Frequency:
                return K_HERTZ;
            case PartKind::Amount:
                return K_AMOUNT;
            case PartKind::Choice:
                return K_CHOICE;
            case PartKind::Resistor:
            case PartKind::Potentiometer:
                break;
            }
            return K_PLAIN;
        }
    } // namespace

    std::string part_text(const Part& part, float value)
    {
        return face_of(part.kind).text(part, value);
    }

    std::optional<float> typed_part(const Part& part, const std::string& text)
    {
        return face_of(part.kind).typed(part, text);
    }

    bool part_tile(const Canvas& canvas, const Part& part, PartValues& values)
    {
        const Palette& colors = palette();
        const PartFace& face = face_of(part.kind);
        const bool is_changed = values.count(part.id) != 0;
        ImGui::PushID(part.id.c_str());
        const bool worked = face.work(canvas, part, values);
        canvas.text_within({K_TEXT_X, 15.0f}, K_TEXT_WIDTH, part.label,
                           {FontFace::Condensed, 13.0f, colors.dim});
        const bool written =
            face.write(canvas, part, values,
                       {FontFace::Regular, 14.5f, is_changed ? colors.accent : colors.ink});
        ImGui::PopID();
        return worked || written;
    }
} // namespace ui
