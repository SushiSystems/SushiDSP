/**************************************************************************/
/* room_drag.cpp                                                          */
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
 * @file room_drag.cpp
 * @brief Implements the drag that carries a microphone or a furnishing to a room.
 * @author Mustafa Garip
 */

#include "ui/room_drag.hpp"

#include "ui/drag_payload.hpp"
#include "ui/microphone_picture.hpp"
#include "ui/room_picture.hpp"

namespace ui
{
    namespace
    {
        /// @brief Names the two payloads.
        constexpr const char* K_MICROPHONE_PAYLOAD = "SUSHIDSP_MIC";
        constexpr const char* K_FURNITURE_PAYLOAD = "SUSHIDSP_FURNITURE";

        /// @brief Holds the box a dragged furnishing's picture is fitted into.
        constexpr Vec2 K_GHOST{96.0f, 72.0f};

        /// @brief Holds the size of a dragged microphone's picture.
        constexpr Vec2 K_MICROPHONE_GHOST{54.0f, 66.0f};

        /// @brief Reads a payload as a load.
        std::optional<RoomLoad> read(const ImGuiPayload* payload)
        {
            if (const auto kind =
                    read_payload<SushiDSP::room::MicrophoneKind>(payload, K_MICROPHONE_PAYLOAD))
            {
                return RoomLoad{*kind};
            }
            if (const auto item =
                    read_payload<SushiDSP::room::FurnitureId>(payload, K_FURNITURE_PAYLOAD))
            {
                return RoomLoad{*item};
            }
            return std::nullopt;
        }
    } // namespace

    void offer_microphone(const Canvas& canvas, SushiDSP::room::MicrophoneKind kind)
    {
        if (const std::optional<Canvas> ghost = offer_payload(canvas, K_MICROPHONE_PAYLOAD, kind))
        {
            draw_microphone_picture(*ghost, rect_around({0.0f, 0.0f}, K_MICROPHONE_GHOST), kind);
        }
    }

    void offer_furniture(const Canvas& canvas, SushiDSP::room::FurnitureId item)
    {
        if (const std::optional<Canvas> ghost = offer_payload(canvas, K_FURNITURE_PAYLOAD, item))
        {
            draw_furniture_picture(*ghost, rect_around({0.0f, 0.0f}, K_GHOST), item);
        }
    }

    std::optional<RoomLoad> current_room_load()
    {
        return read(ImGui::GetDragDropPayload());
    }

    std::optional<RoomLoad> take_room_load(const Canvas& canvas, const char* id, const Rect& rect,
                                           bool wanted)
    {
        std::optional<RoomLoad> dropped;
        take_payload(canvas, id, rect, wanted, {K_MICROPHONE_PAYLOAD, K_FURNITURE_PAYLOAD},
                     [&dropped](const ImGuiPayload& payload)
                     {
                         dropped = read(&payload);
                     });
        return dropped;
    }
} // namespace ui
