/**************************************************************************/
/* drag_payload.hpp                                                       */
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
 * @file drag_payload.hpp
 * @brief Declares how a value is carried by the pointer from one view to another.
 * @author Mustafa Garip
 */

#pragma once

#include <cstring>
#include <functional>
#include <initializer_list>
#include <optional>

#include <imgui.h>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Starts or continues a drag of the last item.
    /// @param type The payload's name, which its target asks for.
    /// @return A canvas whose origin is the pointer, for the picture under it; nullopt when the
    /// item is not dragged.
    template <typename Value>
    std::optional<Canvas> offer_payload(const Canvas& canvas, const char* type, const Value& value)
    {
        if (!ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceNoPreviewTooltip))
        {
            return std::nullopt;
        }
        ImGui::SetDragDropPayload(type, &value, sizeof(value));
        ImGui::EndDragDropSource();
        return Canvas(ImGui::GetForegroundDrawList(), ImGui::GetIO().MousePos, canvas.scale(),
                      0.85f);
    }

    /// @brief Reads the value of a payload of one name, or nullopt for another or for none.
    template <typename Value>
    std::optional<Value> read_payload(const ImGuiPayload* payload, const char* type)
    {
        if (payload == nullptr || !payload->IsDataType(type))
        {
            return std::nullopt;
        }
        Value value{};
        std::memcpy(&value, payload->Data, sizeof(value));
        return value;
    }

    /// @brief Takes a payload that is dropped on a rectangle this frame.
    /// @param id The ImGui id of the rectangle.
    /// @param wanted False leaves the payload to another target and shows it is refused here.
    /// @param types The names the rectangle takes.
    /// @param read Receives the payload, which lasts as long as the call.
    void take_payload(const Canvas& canvas, const char* id, const Rect& rect, bool wanted,
                      std::initializer_list<const char*> types,
                      const std::function<void(const ImGuiPayload&)>& read);
} // namespace ui
