/**************************************************************************/
/* gear_bodies.hpp                                                        */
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
 * @file gear_bodies.hpp
 * @brief Holds what each shape of gear looks like and where it is switched, one row a shape.
 * @author Mustafa Garip
 * @see panel_library.hpp
 */

#pragma once

#include <optional>
#include <string>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "ui/panel_library.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    /// @brief Holds everything that depends on the shape of a front.
    struct GearBody
    {
            PanelShape shape; ///< Names the shape.

            /// @brief Draws the body without its controls, in the panel's own units.
            void (*draw)(const Canvas& canvas, const PanelDescriptor& panel,
                         const std::string& name, bool on);

            /// @brief Returns the part that switches the gear, or nothing when it has none.
            std::optional<Rect> (*power_area)(const PanelDescriptor& panel);

            bool stands_in_row; ///< True for gear shown beside its neighbours, and not alone.
    };

    /// @brief Returns what a shape looks like.
    const GearBody& body_of(PanelShape shape) noexcept;

    /// @brief Returns the width and the height a cabinet's front is drawn at. Every cabinet is
    /// drawn to one scale.
    Vec2 cabinet_extent(const SushiDSP::room::CabinetGeometry& geometry) noexcept;

    /// @brief Draws a cabinet from the front: box, cloth, the cones behind it and its badge.
    void draw_cabinet_body(const Canvas& canvas, const SushiDSP::room::CabinetGeometry& geometry,
                           const PanelSkin& skin, const std::string& name);
} // namespace ui
