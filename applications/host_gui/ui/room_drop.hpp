/**************************************************************************/
/* room_drop.hpp                                                          */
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
 * @file room_drop.hpp
 * @brief Declares what is dropped into the rooms of the studio and where it lands.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <optional>
#include <variant>

#include <SushiDSP/nodes/room/furniture.hpp>
#include <SushiDSP/nodes/room/microphone_model.hpp>

#include "room_edits.hpp"
#include "ui/geometry.hpp"
#include "ui/scene_camera.hpp"
#include "ui/studio_selection.hpp"
#include "ui/studio_stage.hpp"

namespace ui
{
    /// @brief Holds what is carried to a room: a microphone or a furnishing.
    using RoomLoad = std::variant<SushiDSP::room::MicrophoneKind, SushiDSP::room::FurnitureId>;

    /// @brief Holds a point in one of the rooms.
    struct RoomSpot
    {
            std::size_t room = 0; ///< Holds the room's number.
            Point3 at{};          ///< Holds the point, in the room's own metres.
    };

    /// @brief Finds where a load let go under the pointer lands: a furnishing on the floor, a
    /// microphone at the height of the room's first cabinet.
    /// @param pointer The pointer, in pixels.
    /// @return The point, or nullopt beside the rooms and over a room that takes no more.
    std::optional<RoomSpot> spot_under(const StudioStage& stage, Vec2 pointer,
                                       const RoomLoad& load);

    /// @brief Puts a load down and selects it.
    void put_down(RoomEdits& rooms, StudioSelection& selection, const RoomLoad& load,
                  const RoomSpot& spot);
} // namespace ui
