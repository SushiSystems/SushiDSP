/**************************************************************************/
/* region.cpp                                                             */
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
 * @file region.cpp
 * @brief Implements the part of the window with its own canvas.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/region.hpp"

namespace ui
{
    Region::Region(const Canvas& parent, const char* id, const Rect& rect, Vec2 content)
        : canvas_(open(parent, id, rect, content))
    {

    }

    Region::~Region()
    {
        ImGui::EndChild();
    }

    const Canvas& Region::canvas() const noexcept
    {
        return canvas_;
    }

    Canvas Region::open(const Canvas& parent, const char* id, const Rect& rect, Vec2 content)
    {
        const float scale = parent.scale();
        const bool scrolls = content.x > 0.0f || content.y > 0.0f;
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoSavedSettings;
        if (scrolls)
        {
            ImGui::SetNextWindowContentSize(ImVec2(content.x * scale, content.y * scale));
            flags |= content.x > 0.0f ? ImGuiWindowFlags_HorizontalScrollbar : 0;
        }
        else
        {
            flags |= ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
        }
        ImGui::SetCursorScreenPos(parent.at({rect.x, rect.y}));
        ImGui::BeginChild(id, ImVec2(rect.w * scale, rect.h * scale), false, flags);
        return Canvas(ImGui::GetWindowDrawList(), ImGui::GetCursorScreenPos(), scale);
    }
} // namespace ui
