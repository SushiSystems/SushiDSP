/**************************************************************************/
/* furniture_model.hpp                                                    */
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
 * @file furniture_model.hpp
 * @brief Declares the shapes of the furniture, the people and the gear that stand in a room.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>

#include <SushiDSP/nodes/room/furniture.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "ui/panel_library.hpp"
#include "ui/scene_model.hpp"

namespace ui
{
    /// @brief Holds a place on the floor and the direction a thing's front looks.
    struct FloorPlace
    {
            double x_m = 0.0;     ///< Holds the middle along x.
            double y_m = 0.0;     ///< Holds the middle along y.
            double yaw_rad = 0.0; ///< Holds the turn, zero with the front toward +y.
    };

    /// @brief Builds a piece of furniture or a standing person over the floor area of its nominal
    /// box. A bed's headboard rises above the box, which ends at the mattress.
    /// @param variant Picks a color among a few, so that neighbours differ.
    SceneObject furniture_object(SushiDSP::room::FurnitureId item, const FloorPlace& place,
                                 std::size_t variant = 0);

    /// @brief Builds a person sitting on a chair.
    SceneObject seated_person(const FloorPlace& place, std::size_t variant);

    /// @brief Builds the listener, whose ears are at the pose's height.
    SceneObject listener_object(const SushiDSP::Room::Pose& pose);

    /// @brief Builds a microphone on its stand with the body of its kind, the capsule at the pose.
    SceneObject microphone_object(const SushiDSP::Room::MicrophonePlacement& microphone);

    /// @brief Builds a cabinet with its cloth and cones, and the amplifier that feeds it on top.
    /// @param dress The amplifier's colors.
    /// @param with_head True to stand the amplifier's head on the cabinet.
    SceneObject cabinet_object(const SushiDSP::Room::SourcePlacement& source,
                               const PanelSkin& dress, bool with_head);
} // namespace ui
