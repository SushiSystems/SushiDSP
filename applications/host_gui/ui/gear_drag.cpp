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

#include "gear_catalogue.hpp"
#include "ui/drag_payload.hpp"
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

        /// @brief Lets the last item be dragged as a value, with a piece of gear's picture.
        template <typename Value>
        void offer(const Canvas& canvas, const char* type, const Value& value, std::size_t gear)
        {
            if (const std::optional<Canvas> ghost = offer_payload(canvas, type, value))
            {
                GearDrawing drawing;
                drawing.item = &gear_catalogue()[gear];
                draw_gear(*ghost, rect_around({0.0f, 0.0f}, K_GHOST), drawing);
            }
        }

        /// @brief Reads a payload as a drag.
        std::optional<GearDrag> read(const ImGuiPayload* payload)
        {
            const GearDrag drag{read_payload<std::size_t>(payload, K_GEAR_PAYLOAD),
                                read_payload<SlotId>(payload, K_SLOT_PAYLOAD)};
            const bool held = drag.gear.has_value() || drag.slot.has_value();
            return held ? std::optional<GearDrag>(drag) : std::nullopt;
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
        std::optional<GearDrag> dropped;
        take_payload(canvas, id, rect, wanted, {K_GEAR_PAYLOAD, K_SLOT_PAYLOAD},
                     [&dropped](const ImGuiPayload& payload)
                     {
                         dropped = read(&payload);
                     });
        return dropped;
    }
} // namespace ui
