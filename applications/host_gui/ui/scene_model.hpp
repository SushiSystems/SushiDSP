/**************************************************************************/
/* scene_model.hpp                                                        */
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
 * @file scene_model.hpp
 * @brief Declares the colored shapes a room is drawn with, free of ImGui.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <variant>
#include <vector>

#include "ui/geometry.hpp"
#include "ui/scene_camera.hpp"
#include "ui/scene_solids.hpp"

namespace ui
{
    /// @brief Holds a box of one color.
    struct BoxPiece
    {
            SceneBox corners{}; ///< Holds the corners, in the order oriented_box() gives them.
            Color color = 0;    ///< Holds the color in full light.
    };

    /// @brief Holds a rod.
    struct RodPiece
    {
            Point3 from{};        ///< Holds one end.
            Point3 to{};          ///< Holds the other end.
            double width_m = 0.0; ///< Holds the thickness.
            Color color = 0;      ///< Holds the color.
    };

    /// @brief Holds a flat convex shape seen from one side.
    struct DecalPiece
    {
            std::vector<Point3> corners; ///< Holds the outline, in either direction.
            Point3 facing{};             ///< Holds the direction it is seen from.
            Color color = 0;             ///< Holds the color.
            bool lit = false;            ///< True to shade the color by the light it gets.
    };

    /// @brief Holds one shape of an object.
    using ScenePiece = std::variant<BoxPiece, RodPiece, DecalPiece>;

    /// @brief Holds one thing in a room.
    struct SceneObject
    {
            Point3 anchor{};                ///< Holds the point its distance is measured to.
            bool ordered = false;           ///< True when the pieces are drawn as listed.
            std::vector<ScenePiece> pieces; ///< Holds the shapes.
    };
} // namespace ui
