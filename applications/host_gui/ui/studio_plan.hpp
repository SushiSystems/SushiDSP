/**************************************************************************/
/* studio_plan.hpp                                                        */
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
 * @file studio_plan.hpp
 * @brief Declares where the rooms of a rig stand beside each other and keeps things inside them.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "ui/geometry.hpp"
#include "ui/scene_camera.hpp"

namespace ui
{
    /// @brief Holds where each room on show stands, in metres of one shared floor.
    struct StudioPlan
    {
            /// @brief Holds one room.
            struct Place
            {
                    std::size_t room = 0;          ///< Holds the room's number.
                    Point3 origin{};               ///< Holds where its own zero is.
                    SushiDSP::room::Vec3 size{};   ///< Holds its dimensions.
            };

            std::vector<Place> places; ///< Holds the rooms on show, from left to right.
            Point3 centre{};           ///< Holds the point a camera looks at to see them all.
            double reach_m = 1.0;      ///< Holds how far the farthest corner is from there.
    };

    /// @brief Stands rooms side by side along x, with a gap between them that keeps them apart.
    /// @param rooms Every room of the rig.
    /// @param only The one room to show, or nullopt for all.
    StudioPlan plan_studio(const std::vector<SushiDSP::Room::Arrangement>& rooms,
                           std::optional<std::size_t> only);

    /// @brief Aims a camera so that every room on show fills a part of its viewport.
    /// @param camera The camera, its viewport and its angles set; both are kept.
    /// @param frame The part to fill, in the viewport's pixels.
    SceneCamera framed(const StudioPlan& plan, SceneCamera camera, const Rect& frame);

    /// @brief Finds the room whose floor a point is on.
    /// @return The room's number, or nullopt for a point between the rooms.
    std::optional<std::size_t> room_at(const StudioPlan& plan, const Point3& point) noexcept;

    /// @brief Brings the listener and every cabinet, microphone and placed furnishing inside the
    /// walls, after a dimension shrank under one of them.
    void keep_inside(SushiDSP::Room::Arrangement& arrangement);
} // namespace ui
