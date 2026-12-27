/**************************************************************************/
/* bake_window.cpp                                                        */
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
 * @file bake_window.cpp
 * @brief Implements the window a person signs gear in before it is baked.
 * @author Mustafa Garip
 */

#include "ui/bake_window.hpp"

#include <cstddef>

#include <imgui.h>

#include "ui/text_field.hpp"
#include "ui/theme.hpp"

namespace ui
{
    void BakeWindow::open()
    {
        asks_to_open_ = true;
        line_.clear();
    }

    void BakeWindow::report(const std::string& line, bool succeeded)
    {
        line_ = line;
        succeeded_ = succeeded;
    }

    bool BakeWindow::field(const char* label, const char* hint, std::size_t place,
                           std::string& text)
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(label);
        ImGui::SameLine(5.0f * ImGui::GetFontSize());
        ImGui::SetNextItemWidth(20.0f * ImGui::GetFontSize());
        std::array<char, 200>& buffer = buffers_[place];
        ImGui::PushID(label);
        const bool changed = TextField("##field", buffer.data(), buffer.size(), text, hint);
        ImGui::PopID();
        if (changed)
        {
            text = buffer.data();
        }
        return changed;
    }

    BakeAnswer BakeWindow::draw(const PackageLabels& labels)
    {
        BakeAnswer answer;
        if (asks_to_open_)
        {
            ImGui::OpenPopup("bake");
            asks_to_open_ = false;
        }
        if (!ImGui::BeginPopup("bake"))
        {
            return answer;
        }
        ImGui::TextUnformatted("Bake it into one file");
        answer.changed = field("Name", "What it is called", 0, labels.name) || answer.changed;
        answer.changed = field("Author", "Who made it", 1, labels.author) || answer.changed;
        answer.changed =
            field("Licence", "What others may do with it, e.g. CC BY 4.0", 2, labels.licence) ||
            answer.changed;
        answer.changed = field("Notes", "A sentence about it", 3, labels.notes) || answer.changed;
        ImGui::BeginDisabled(labels.name.empty());
        answer.bakes = ImGui::Button("Bake");
        ImGui::EndDisabled();
        if (!line_.empty())
        {
            const Color color = succeeded_ ? palette().accent : palette().refusal;
            ImGui::PushTextWrapPos(26.0f * ImGui::GetFontSize());
            ImGui::TextColored(to_imvec4(color), "%s", line_.c_str());
            ImGui::PopTextWrapPos();
        }
        ImGui::EndPopup();
        return answer;
    }
} // namespace ui
