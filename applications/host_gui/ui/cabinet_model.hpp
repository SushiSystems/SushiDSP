/**************************************************************************/
/* cabinet_model.hpp                                                      */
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
 * @file cabinet_model.hpp
 * @brief Declares the shape of a cabinet: its box, its cloth, its speakers and its back.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "ui/panel_library.hpp"
#include "ui/scene_model.hpp"

namespace ui
{
    /// @brief Holds what is shown of a cabinet beside its box.
    struct CabinetDetail
    {
            bool cloth = true;              ///< Covers the speakers with the grille cloth.
            std::optional<PanelSkin> head;  ///< Holds the colors of a head that stands on it.
            std::optional<std::size_t> lit; ///< Names the speaker to mark, or none.
            Color mark = 0;                 ///< Holds the color it is marked in.
    };

    /// @brief Builds a cabinet. Through an open back its magnets show.
    /// @param dress The colors of its covering.
    SceneObject cabinet_object(const SushiDSP::Room::SourcePlacement& source,
                               const PanelSkin& dress, const CabinetDetail& detail);

    /// @brief Returns the rim of a speaker's frame, in the baffle's plane.
    /// @param speaker The speaker, below the cabinet's driver_count().
    std::vector<Point3> speaker_rim(const SushiDSP::Room::SourcePlacement& source,
                                    std::size_t speaker);

    /// @brief Stands a cabinet on the floor at the origin, its front turned into the light.
    SushiDSP::Room::SourcePlacement
    standing_cabinet(const SushiDSP::room::CabinetGeometry& geometry);
} // namespace ui
