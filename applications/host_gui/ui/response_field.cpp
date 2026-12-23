/**************************************************************************/
/* response_field.cpp                                                     */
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
 * @file response_field.cpp
 * @brief Implements the field for a cabinet's impulse response.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/response_field.hpp"

#include <cstddef>

#include <imgui.h>

#include "ui/file_browser.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Returns the part of a path after its last separator.
        std::string file_name_of(const std::string& path)
        {
            const std::size_t cut = path.find_last_of("/\\");
            return cut == std::string::npos ? path : path.substr(cut + 1);
        }
    } // namespace

    void ResponseField::draw(CabinetResponses& responses, SlotId cabinet,
                             const std::string& default_directory)
    {
        if (cabinet_ != cabinet)
        {
            cabinet_ = cabinet;
            refusal_.clear();
            open_ = false;
        }
        const std::string path = responses.cabinet_path(cabinet);
        const std::string name = path.empty() ? "Choose a response..." : file_name_of(path);
        if (ImGui::Button((name + "##response").c_str(), ImVec2(-1.0f, 0.0f)))
        {
            open_ = true;
            directory_ = responses.ir_folder().empty() ? default_directory : responses.ir_folder();
        }
        if (ImGui::IsItemHovered() && !path.empty())
        {
            ImGui::SetTooltip("%s", path.c_str());
        }
        if (path.empty())
        {
            ImGui::TextDisabled("Raw: the amplifier plays straight through.");
        }
        if (!refusal_.empty())
        {
            ImGui::PushStyleColor(ImGuiCol_Text, to_imvec4(palette().refusal));
            ImGui::TextWrapped("%s", refusal_.c_str());
            ImGui::PopStyleColor();
        }
        draw_browser(responses, cabinet);
    }

    void ResponseField::draw_browser(CabinetResponses& responses, SlotId cabinet)
    {
        if (!open_)
        {
            return;
        }
        const float unit = ImGui::GetFontSize();
        ImGui::SetNextWindowSize(ImVec2(40.0f * unit, 28.0f * unit), ImGuiCond_Appearing);
        if (ImGui::Begin("Impulse response", &open_, ImGuiWindowFlags_NoSavedSettings))
        {
            const std::string opened_at = directory_;
            const std::optional<std::string> picked =
                FileBrowser("response_browser", directory_, ".wav");
            if (directory_ != opened_at)
            {
                responses.set_ir_folder(directory_);
            }
            if (picked.has_value())
            {
                refusal_.clear();
                responses.set_cabinet(cabinet, *picked, refusal_);
                open_ = false;
            }
        }
        ImGui::End();
    }
} // namespace ui
