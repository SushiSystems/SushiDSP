/**************************************************************************/
/* number_entry.cpp                                                       */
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
 * @file number_entry.cpp
 * @brief Implements the small field an exact number is typed into, and the numbers that open it.
 * @author Mustafa Garip
 */

#include "ui/number_entry.hpp"

#include <array>
#include <cstdio>
#include <optional>

#include <imgui.h>

#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    bool number_is_asked(const char* id, bool opens)
    {
        if (opens)
        {
            ImGui::OpenPopup(id);
        }
        return ImGui::IsPopupOpen(id);
    }

    bool ask_number(const char* id, const NumberQuestion& question)
    {
        if (!ImGui::BeginPopup(id))
        {
            return false;
        }
        bool& is_refused = *ImGui::GetStateStorage()->GetBoolRef(ImGui::GetID("refused"), false);
        ImGui::TextUnformatted(question.label.c_str());
        if (ImGui::IsWindowAppearing())
        {
            is_refused = false;
            ImGui::SetKeyboardFocusHere();
        }
        std::array<char, 64> text{};
        std::snprintf(text.data(), text.size(), "%s", question.shown.c_str());
        ImGui::SetNextItemWidth(9.0f * ImGui::GetFontSize());
        const bool entered = ImGui::InputText("##number", text.data(), text.size(),
                                              ImGuiInputTextFlags_EnterReturnsTrue |
                                                  ImGuiInputTextFlags_AutoSelectAll);
        bool taken = false;
        if (entered)
        {
            const bool is_other = question.shown != text.data();
            taken = is_other && question.take(text.data());
            is_refused = is_other && !taken;
            if (is_refused)
            {
                ImGui::SetKeyboardFocusHere(-1);
            }
            else
            {
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::PushStyleColor(ImGuiCol_Text,
                              to_imvec4(is_refused ? palette().refusal : palette().dim));
        ImGui::TextUnformatted(is_refused ? "This is no number" : question.range.c_str());
        ImGui::PopStyleColor();
        ImGui::EndPopup();
        return taken;
    }

    bool ask_value(const char* id, const SushiDSP::ParameterDescriptor& param, float& value,
                   const NumberForm& form)
    {
        const float before = value;
        const auto take = [&](const std::string& text)
        {
            const std::optional<float> typed = form.read(param, text);
            value = typed.value_or(value);
            return typed.has_value();
        };
        ask_number(id, {param.label, form.write(param, value),
                        form.write(param, param.min) + " to " + form.write(param, param.max),
                        take});
        return value != before;
    }

    bool number_label(const Canvas& canvas, const char* id, Vec2 at, const std::string& text,
                      const TextStyle& style)
    {
        const float width = canvas.text_width(text, style);
        const float left = style.align == Align::Left     ? at.x
                           : style.align == Align::Centre ? at.x - 0.5f * width
                                                          : at.x - width;
        const Rect area{left - 3.0f, at.y - 0.6f * style.size, width + 6.0f, 1.2f * style.size};
        const Press press = press_area(canvas, id, area);
        tip("Double click to type a number");
        TextStyle written = style;
        if (press.hovered)
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);
            written.color = palette().accent;
        }
        canvas.text(at, text, written);
        return press.doubled || press.menu;
    }

    bool value_reading(const Canvas& canvas, const char* id, Vec2 at, const std::string& text,
                       const TextStyle& style, const SushiDSP::ParameterDescriptor& param,
                       float& value, const NumberForm& form)
    {
        ImGui::PushID(id);
        const bool opens = number_label(canvas, "reading", at, text, style);
        const bool changed =
            number_is_asked("type", opens) && ask_value("type", param, value, form);
        ImGui::PopID();
        return changed;
    }
} // namespace ui
