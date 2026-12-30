/**************************************************************************/
/* drag_payload.cpp                                                       */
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
 * @file drag_payload.cpp
 * @brief Implements the rectangle that takes what the pointer carries.
 * @author Mustafa Garip
 */

#include "ui/drag_payload.hpp"

#include <imgui_internal.h>

namespace ui
{
    void take_payload(const Canvas& canvas, const char* id, const Rect& rect, bool wanted,
                      std::initializer_list<const char*> types,
                      const std::function<void(const ImGuiPayload&)>& read)
    {
        const ImRect bounds(canvas.at({rect.x, rect.y}),
                            canvas.at({rect.x + rect.w, rect.y + rect.h}));
        if (!ImGui::BeginDragDropTargetCustom(bounds, ImGui::GetID(id)))
        {
            return;
        }
        if (wanted)
        {
            for (const char* type : types)
            {
                // ImGui empties a delivered payload when the target ends.
                if (const ImGuiPayload* const payload = ImGui::AcceptDragDropPayload(
                        type, ImGuiDragDropFlags_AcceptNoDrawDefaultRect))
                {
                    read(*payload);
                }
            }
        }
        else
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_NotAllowed);
        }
        ImGui::EndDragDropTarget();
    }
} // namespace ui
