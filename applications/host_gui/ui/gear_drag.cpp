/**************************************************************************/
/* gear_drag.cpp                                                          */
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
 * @file gear_drag.cpp
 * @brief Implements dragging gear between the views.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/gear_drag.hpp"

#include <cstring>

#include <imgui.h>
#include <imgui_internal.h>

#include "ui/gear_art.hpp"

namespace ui
{
    namespace
    {
        /// @brief Names the two payloads.
        constexpr const char* K_GEAR_PAYLOAD = "SUSHIDSP_GEAR";
        constexpr const char* K_SLOT_PAYLOAD = "SUSHIDSP_SLOT";

        /// @brief Holds the box a dragged picture is fitted into.
        constexpr Vec2 K_GHOST{132.0f, 72.0f};

        /// @brief Starts or continues a drag from the last item.
        template <typename Value>
        void offer(const Canvas& canvas, const char* payload, const Value& value, std::size_t gear)
        {
            if (!ImGui::BeginDragDropSource(ImGuiDragDropFlags_SourceNoPreviewTooltip))
            {
                return;
            }
            ImGui::SetDragDropPayload(payload, &value, sizeof(value));
            const Canvas ghost(ImGui::GetForegroundDrawList(), ImGui::GetIO().MousePos,
                               canvas.scale(), 0.85f);
            GearDrawing drawing;
            drawing.item = &gear_catalogue()[gear];
            draw_gear(ghost, rect_around({0.0f, 0.0f}, K_GHOST), drawing);
            ImGui::EndDragDropSource();
        }

        /// @brief Reads a payload as a drag.
        std::optional<GearDrag> read(const ImGuiPayload* payload)
        {
            GearDrag drag;
            if (payload == nullptr)
            {
                return std::nullopt;
            }
            if (payload->IsDataType(K_GEAR_PAYLOAD))
            {
                std::size_t gear = 0;
                std::memcpy(&gear, payload->Data, sizeof(gear));
                drag.gear = gear;
                return drag;
            }
            if (payload->IsDataType(K_SLOT_PAYLOAD))
            {
                SlotId slot = 0;
                std::memcpy(&slot, payload->Data, sizeof(slot));
                drag.slot = slot;
                return drag;
            }
            return std::nullopt;
        }
    } // namespace

    void offer_gear(const Canvas& canvas, std::size_t gear)
    {
        offer(canvas, K_GEAR_PAYLOAD, gear, gear);
    }

    void offer_slot(const Canvas& canvas, SlotId slot, std::size_t gear)
    {
        offer(canvas, K_SLOT_PAYLOAD, slot, gear);
    }

    std::optional<GearDrag> current_drag()
    {
        return read(ImGui::GetDragDropPayload());
    }

    std::optional<GearDrag> take_drop(const Canvas& canvas, const char* id, const Rect& rect,
                                      bool wanted)
    {
        const ImRect bounds(canvas.at({rect.x, rect.y}),
                            canvas.at({rect.x + rect.w, rect.y + rect.h}));
        if (!ImGui::BeginDragDropTargetCustom(bounds, ImGui::GetID(id)))
        {
            return std::nullopt;
        }
        std::optional<GearDrag> dropped;
        if (wanted)
        {
            for (const char* type : {K_GEAR_PAYLOAD, K_SLOT_PAYLOAD})
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(
                        type, ImGuiDragDropFlags_AcceptNoDrawDefaultRect))
                {
                    dropped = read(payload);
                }
            }
        }
        else
        {
            ImGui::SetMouseCursor(ImGuiMouseCursor_NotAllowed);
        }
        ImGui::EndDragDropTarget();
        return dropped;
    }
} // namespace ui
