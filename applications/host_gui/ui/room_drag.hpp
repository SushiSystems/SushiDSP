/**************************************************************************/
/* room_drag.hpp                                                          */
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
 * @file room_drag.hpp
 * @brief Declares the drag that carries a microphone or a furnishing to a room.
 * @author Mustafa Garip
 */

#pragma once

#include <optional>

#include <SushiDSP/nodes/room/furniture.hpp>
#include <SushiDSP/nodes/room/microphone_model.hpp>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/room_drop.hpp"

namespace ui
{
    /// @brief Lets the last item be dragged as a new microphone, with its picture.
    void offer_microphone(const Canvas& canvas, SushiDSP::room::MicrophoneKind kind);

    /// @brief Lets the last item be dragged as a new furnishing, with its picture.
    void offer_furniture(const Canvas& canvas, SushiDSP::room::FurnitureId item);

    /// @brief Reads what is being dragged to a room anywhere in the window, or nullopt.
    std::optional<RoomLoad> current_room_load();

    /// @brief Takes a load that is dropped on a rectangle this frame.
    /// @param id The ImGui id of the rectangle.
    /// @param wanted False shows it is refused where the pointer is.
    std::optional<RoomLoad> take_room_load(const Canvas& canvas, const char* id, const Rect& rect,
                                           bool wanted);
} // namespace ui
