/**************************************************************************/
/* surface_layout.hpp                                                     */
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
 * @file surface_layout.hpp
 * @brief Declares where a room's faces lie, where the patches on them go and what they look like.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <utility>
#include <vector>

#include <SushiDSP/nodes/room/materials.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>

#include "ui/geometry.hpp"
#include "ui/scene_camera.hpp"

namespace ui
{
    /// @brief Holds one face of a room as a rectangle with its own two directions.
    struct SurfaceFrame
    {
            Point3 origin{};     ///< Holds the corner the two directions start at.
            Point3 across{};     ///< Holds the first direction: level, along a wall.
            Point3 up{};         ///< Holds the second one: upward on a wall, along y on a floor.
            Point3 inward{};     ///< Holds the direction into the room.
            double width = 0.0;  ///< Holds the size along `across`, in metres.
            double height = 0.0; ///< Holds the size along `up`, in metres.

            /// @brief Returns a point of the face.
            Point3 at(double along, double upward) const noexcept;
    };

    /// @brief Returns one face of a room.
    SurfaceFrame surface_frame(SushiDSP::room::Surface surface,
                               const SushiDSP::room::Vec3& dimensions) noexcept;

    /// @brief Holds where one patch is drawn on its face, in metres from the face's origin.
    struct SurfacePatch
    {
            SushiDSP::room::MaterialId material{}; ///< Holds what it is made of.
            double left = 0.0;                     ///< Holds its left edge.
            double bottom = 0.0;                   ///< Holds its lower edge.
            double width = 0.0;                    ///< Holds its width.
            double height = 0.0;                   ///< Holds its height.
    };

    /// @brief Lays the patches of one face out side by side: doors stand on the floor, windows
    /// hang at eye height, curtains and panels reach from the floor up. A patch keeps the area the
    /// room holds, unless its face is too small for it.
    std::vector<SurfacePatch> place_patches(const SushiDSP::room::RoomScene& shell,
                                            SushiDSP::room::Surface surface);

    /// @brief Holds what a material looks like.
    struct MaterialLook
    {
            Color base;      ///< Holds its color.
            Color line;      ///< Holds the color of its joints.
            double step_x;   ///< Holds the joints' distance across, in metres; 0 for none.
            double step_y;   ///< Holds the joints' distance upward, in metres; 0 for none.
            bool staggered;  ///< True when every other row is moved half a step.
    };

    /// @brief Returns what a material looks like.
    const MaterialLook& material_look(SushiDSP::room::MaterialId material) noexcept;

    /// @brief Lists the joints of a material over a rectangle, in metres from its corner. A large
    /// rectangle gets wider steps, so that no direction holds more than fifty.
    std::vector<std::pair<Vec2, Vec2>> joints_of(const MaterialLook& look, double width,
                                                 double height);
} // namespace ui
