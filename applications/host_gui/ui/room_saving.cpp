/**************************************************************************/
/* room_saving.cpp                                                        */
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
 * @file room_saving.cpp
 * @brief Implements the field a room is saved under a name in.
 * @author Mustafa Garip
 */

#include "ui/room_saving.hpp"

#include <cstdio>

#include <imgui.h>

#include "ui/theme.hpp"

namespace ui
{
    void RoomSaving::open(const std::string& name)
    {
        std::snprintf(name_.data(), name_.size(), "%s", name.c_str());
        refusal_.clear();
        ImGui::OpenPopup("save_room");
    }

    void RoomSaving::draw(const SushiDSP::Room::Arrangement& room, RoomShelf& shelf)
    {
        if (!ImGui::BeginPopup("save_room"))
        {
            return;
        }
        ImGui::TextUnformatted("Save the room as");
        if (ImGui::IsWindowAppearing())
        {
            ImGui::SetKeyboardFocusHere();
        }
        ImGui::SetNextItemWidth(18.0f * ImGui::GetFontSize());
        const bool entered = ImGui::InputText("##name", name_.data(), name_.size(),
                                              ImGuiInputTextFlags_EnterReturnsTrue);
        const std::string name = name_.data();
        const bool pressed = ImGui::Button(shelf.replaces(name) ? "Replace" : "Save");
        if ((entered || pressed) && shelf.put(name, room, refusal_))
        {
            ImGui::CloseCurrentPopup();
        }
        if (!refusal_.empty())
        {
            ImGui::PushStyleColor(ImGuiCol_Text, to_imvec4(palette().refusal));
            ImGui::TextUnformatted(refusal_.c_str());
            ImGui::PopStyleColor();
        }
        ImGui::EndPopup();
    }
} // namespace ui
