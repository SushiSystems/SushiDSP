/**************************************************************************/
/* room_picture.hpp                                                       */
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
 * @file room_picture.hpp
 * @brief Declares the small pictures of the shipped rooms.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/nodes/room/furniture.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_preset.hpp>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Draws a room with what stands in it, seen from above its near corner.
    void draw_room_picture(const Canvas& canvas, const Rect& rect,
                           const SushiDSP::Room::Arrangement& arrangement);

    /// @brief Draws a shipped room as it is built, seen from above its near corner.
    void draw_room_picture(const Canvas& canvas, const Rect& rect, SushiDSP::room::RoomKind kind);

    /// @brief Draws a furnishing or a person alone, seen from the same side as a room.
    void draw_furniture_picture(const Canvas& canvas, const Rect& rect,
                                SushiDSP::room::FurnitureId item);
} // namespace ui
