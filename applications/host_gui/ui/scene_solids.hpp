/**************************************************************************/
/* scene_solids.hpp                                                       */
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
 * @file scene_solids.hpp
 * @brief Declares the boxes and cones the room scene draws and where a microphone stands to a cone.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>
#include "ui/scene_camera.hpp"

namespace ui
{
    /// @brief Holds a box's eight corners in room space: 0 to 3 round the bottom, 4 to 7 above
    /// them in the same order.
    using SceneBox = std::array<Point3, 8>;

    /// @brief Lists the corner pairs that are a box's twelve edges.
    inline constexpr std::array<std::array<std::uint8_t, 2>, 12> K_BOX_EDGES = {
        {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6},
         {3, 7}}};

    /// @brief Counts the points a cone's outline is drawn with.
    inline constexpr std::size_t K_CONE_OUTLINE_POINTS = 20;

    /// @brief Builds a box turned about the vertical.
    /// @param centre The box's centre.
    /// @param yaw_rad The direction its length runs along, zero along +x.
    /// @param length_m Its size along that direction.
    /// @param width_m Its size across it.
    /// @param height_m Its size upward.
    SceneBox oriented_box(const Point3& centre, double yaw_rad, double length_m, double width_m,
                          double height_m);

    /// @brief Builds a cabinet's box: the baffle is the face the pose stands on and the box runs
    /// back from it.
    /// @param pose The baffle's centre and facing.
    SceneBox cabinet_box(const SushiDSP::Room::Pose& pose,
                         const SushiDSP::room::CabinetGeometry& geometry);

    /// @brief Returns where one cone's centre stands on the baffle.
    /// @param driver The cone, below geometry.driver_count().
    Point3 cone_centre(const SushiDSP::Room::Pose& pose,
                       const SushiDSP::room::CabinetGeometry& geometry, std::uint32_t driver);

    /// @brief Returns the rim of one cone as points round its centre, in the baffle's plane.
    /// @param driver The cone, below geometry.driver_count().
    std::array<Point3, K_CONE_OUTLINE_POINTS>
    cone_outline(const SushiDSP::Room::Pose& pose, const SushiDSP::room::CabinetGeometry& geometry,
                 std::uint32_t driver);

    /// @brief Builds a placed furnishing's box, standing on the floor.
    SceneBox furnishing_box(const SushiDSP::room::RoomScene::Furnishing& furnishing);

    /// @brief Says where a microphone stands to the cone nearest it.
    struct MicrophoneAim
    {
            std::size_t source = 0;     ///< The cabinet's index in the arrangement.
            std::uint32_t driver = 0;   ///< The cone's index on that cabinet.
            double distance_m = 0.0;    ///< From the capsule to the cone's centre.
            double in_front_m = 0.0;    ///< From the baffle's plane; negative behind it.
            double aside_m = 0.0;       ///< From the cone's axis toward the cabinet's left.
            double above_m = 0.0;       ///< From the cone's axis upward.
    };

    /// @brief Finds the cone nearest a point among every cabinet in the room.
    /// @param arrangement The room.
    /// @param position The capsule's position.
    /// @return The aim, or nullopt when the room holds no cabinet.
    std::optional<MicrophoneAim> nearest_cone(const SushiDSP::Room::Arrangement& arrangement,
                                              const SushiDSP::room::Vec3& position);

    /// @brief Names one cone as someone facing the baffle sees it: "top left", "right", "centre".
    /// @param driver The cone, below geometry.driver_count().
    const char* cone_label(const SushiDSP::room::CabinetGeometry& geometry, std::uint32_t driver);

    /// @brief Returns the pose of a microphone placed against one cone and facing the baffle.
    /// @param pose The cabinet's baffle centre and facing.
    /// @param driver The cone, below geometry.driver_count().
    /// @param in_front_m How far in front of the baffle's plane the capsule stands; negative
    /// behind it, where the microphone faces the back of the box.
    /// @param aside_m How far from the cone's axis toward the cabinet's left.
    /// @param above_m How far above the cone's axis.
    SushiDSP::Room::Pose microphone_on_cone(const SushiDSP::Room::Pose& pose,
                                            const SushiDSP::room::CabinetGeometry& geometry,
                                            std::uint32_t driver, double in_front_m,
                                            double aside_m, double above_m);

    /// @brief Returns how far a point is from a box, of its way in front of the baffle.
    /// @return Metres in front of the baffle, or as a negative number behind the back; 0 inside.
    double way_from_box(double in_front_m, double depth_m) noexcept;

    /// @brief Returns how far in front of the baffle a point outside a box stands, the inverse of
    /// way_from_box().
    double way_from_baffle(double from_box_m, double depth_m) noexcept;
} // namespace ui
