/**************************************************************************/
/* room_model.hpp                                                         */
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
 * @file room_model.hpp
 * @brief Declares what stands in a room as shapes, free of ImGui.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>

#include "ui/furniture_model.hpp"
#include "ui/panel_library.hpp"
#include "ui/scene_model.hpp"

namespace ui
{
    /// @brief Holds how one cabinet of a room is dressed.
    struct CabinetLook
    {
            std::uint64_t id = 0; ///< Holds the cabinet's identity in the arrangement.
            PanelSkin dress{};    ///< Holds its colors.
            bool head = false;    ///< True to stand the amplifier that feeds it on it.
            PanelSkin head_dress{}; ///< Holds the colors of that amplifier.
    };

    /// @brief Holds one furnishing that has no place of its own and where it is drawn.
    struct SpreadItem
    {
            SushiDSP::room::FurnitureId item{}; ///< Holds what it is.
            FloorPlace place;                   ///< Holds where it is drawn.
            bool seated = false;                ///< True for a person who takes a chair.
    };

    /// @brief Finds places for the furnishings that absorb evenly over the room: chairs and people
    /// in rows that face the first cabinet when there are many, everything else along the walls.
    /// @param most The most things to place.
    std::vector<SpreadItem> spread_out(const SushiDSP::Room::Arrangement& arrangement,
                                       std::size_t most);

    /// @brief Lists everything that stands in a room.
    /// @param looks How the cabinets are dressed; one that is missing is drawn plain.
    /// @param most The most furnishings without a place to draw.
    std::vector<SceneObject> room_objects(const SushiDSP::Room::Arrangement& arrangement,
                                          const std::vector<CabinetLook>& looks,
                                          std::size_t most);
} // namespace ui
