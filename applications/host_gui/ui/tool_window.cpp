/**************************************************************************/
/* tool_window.cpp                                                        */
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
 * @file tool_window.cpp
 * @brief Implements the small window that floats over a page.
 * @author Mustafa Garip
 */

#include "ui/tool_window.hpp"

#include <imgui.h>

namespace ui
{
    ToolWindow::ToolWindow(const Canvas& page, const std::string& title, const Rect& place,
                           bool& is_open)
        : canvas_(open(page, title, place, is_open))
    {

    }

    ToolWindow::~ToolWindow()
    {
        ImGui::End();
    }

    const Canvas& ToolWindow::canvas() const noexcept
    {
        return canvas_;
    }

    Canvas ToolWindow::open(const Canvas& page, const std::string& title, const Rect& place,
                            bool& is_open)
    {
        const float scale = page.scale();
        ImGui::SetNextWindowPos(page.at({place.x, place.y}), ImGuiCond_Appearing);
        ImGui::SetNextWindowContentSize(ImVec2(place.w * scale, place.h * scale));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin(title.c_str(), &is_open,
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse |
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
                         ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar();
        return Canvas(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), scale);
    }
} // namespace ui
