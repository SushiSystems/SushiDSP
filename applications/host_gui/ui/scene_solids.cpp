/**************************************************************************/
/* scene_solids.cpp                                                       */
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
 * @file scene_solids.cpp
 * @brief Implements the room scene's boxes, cone outlines and the microphone's aim.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/scene_solids.hpp"

#include <algorithm>
#include <cmath>

#include <SushiDSP/nodes/room/furniture.hpp>

namespace ui
{
    namespace
    {
        /// @brief Holds pi.
        constexpr double K_PI = 3.14159265358979323846;

        /// @brief Returns a point moved along a cabinet's left and upward from another.
        Point3 on_baffle(const SushiDSP::Room::Pose& pose, double left_m, double up_m)
        {
            // The cabinet's left is its forward turned a quarter turn counter-clockwise.
            return Point3{pose.position.x - std::sin(pose.yaw_rad) * left_m,
                          pose.position.y + std::cos(pose.yaw_rad) * left_m,
                          pose.position.z + up_m};
        }
    } // namespace

    SceneBox oriented_box(const Point3& centre, double yaw_rad, double length_m, double width_m,
                          double height_m)
    {
        const double along_x = std::cos(yaw_rad);
        const double along_y = std::sin(yaw_rad);
        const double half_length = 0.5 * length_m;
        const double half_width = 0.5 * width_m;
        const double half_height = 0.5 * height_m;
        const double signs[4][2] = {{-1.0, -1.0}, {1.0, -1.0}, {1.0, 1.0}, {-1.0, 1.0}};
        SceneBox box{};
        for (std::size_t corner = 0; corner < 4; ++corner)
        {
            const double along = signs[corner][0] * half_length;
            const double across = signs[corner][1] * half_width;
            const double x = centre.x + along * along_x - across * along_y;
            const double y = centre.y + along * along_y + across * along_x;
            box[corner] = Point3{x, y, centre.z - half_height};
            box[corner + 4] = Point3{x, y, centre.z + half_height};
        }
        return box;
    }

    SceneBox cabinet_box(const SushiDSP::Room::Pose& pose,
                         const SushiDSP::room::CabinetGeometry& geometry)
    {
        const double back = 0.5 * geometry.depth_m;
        const Point3 centre{pose.position.x - std::cos(pose.yaw_rad) * back,
                            pose.position.y - std::sin(pose.yaw_rad) * back, pose.position.z};
        return oriented_box(centre, pose.yaw_rad, geometry.depth_m, geometry.baffle_width_m,
                            geometry.height_m);
    }

    Point3 cone_centre(const SushiDSP::Room::Pose& pose,
                       const SushiDSP::room::CabinetGeometry& geometry, std::uint32_t driver)
    {
        return on_baffle(pose, geometry.driver_left_m(driver), geometry.driver_up_m(driver));
    }

    std::array<Point3, K_CONE_OUTLINE_POINTS>
    cone_outline(const SushiDSP::Room::Pose& pose, const SushiDSP::room::CabinetGeometry& geometry,
                 std::uint32_t driver)
    {
        std::array<Point3, K_CONE_OUTLINE_POINTS> outline{};
        for (std::size_t point = 0; point < K_CONE_OUTLINE_POINTS; ++point)
        {
            const double angle =
                2.0 * K_PI * static_cast<double>(point) / static_cast<double>(K_CONE_OUTLINE_POINTS);
            outline[point] = on_baffle(
                pose, geometry.driver_left_m(driver) + geometry.cone_radius_m * std::cos(angle),
                geometry.driver_up_m(driver) + geometry.cone_radius_m * std::sin(angle));
        }
        return outline;
    }

    SceneBox furnishing_box(const SushiDSP::room::RoomScene::Furnishing& furnishing)
    {
        const SushiDSP::room::FurnitureItem& row = SushiDSP::room::furniture(furnishing.item);
        const double height = static_cast<double>(row.box_m[2]);
        return oriented_box(Point3{furnishing.x_m, furnishing.y_m, 0.5 * height},
                            furnishing.yaw_rad, static_cast<double>(row.box_m[0]),
                            static_cast<double>(row.box_m[1]), height);
    }

    std::optional<MicrophoneAim> nearest_cone(const SushiDSP::Room::Arrangement& arrangement,
                                              const SushiDSP::room::Vec3& position)
    {
        std::optional<MicrophoneAim> nearest;
        const auto& sources = arrangement.sources();
        for (std::size_t source = 0; source < sources.size(); ++source)
        {
            const SushiDSP::Room::Pose& pose = sources[source].pose;
            const SushiDSP::room::CabinetGeometry& geometry = sources[source].cabinet;
            const double forward_x = std::cos(pose.yaw_rad);
            const double forward_y = std::sin(pose.yaw_rad);
            for (std::uint32_t driver = 0; driver < geometry.driver_count(); ++driver)
            {
                const Point3 centre = cone_centre(pose, geometry, driver);
                const double dx = position.x - centre.x;
                const double dy = position.y - centre.y;
                const double dz = position.z - centre.z;
                const double distance = std::sqrt(dx * dx + dy * dy + dz * dz);
                if (nearest.has_value() && distance >= nearest->distance_m)
                {
                    continue;
                }
                const double in_front = dx * forward_x + dy * forward_y;
                // The cabinet's left is its forward turned a quarter turn counter-clockwise.
                const double aside = dy * forward_x - dx * forward_y;
                nearest = MicrophoneAim{source, driver, distance, in_front, aside, dz};
            }
        }
        return nearest;
    }

    const char* cone_label(const SushiDSP::room::CabinetGeometry& geometry, std::uint32_t driver)
    {
        // The cabinet's own left is the right of someone facing its baffle.
        const bool viewers_right = geometry.driver_left_m(driver) > 0.0;
        const bool top = geometry.driver_up_m(driver) > 0.0;
        if (geometry.driver_columns < 2u && geometry.driver_rows < 2u)
        {
            return "centre";
        }
        if (geometry.driver_rows < 2u)
        {
            return viewers_right ? "right" : "left";
        }
        if (geometry.driver_columns < 2u)
        {
            return top ? "top" : "bottom";
        }
        if (top)
        {
            return viewers_right ? "top right" : "top left";
        }
        return viewers_right ? "bottom right" : "bottom left";
    }

    SushiDSP::Room::Pose microphone_on_cone(const SushiDSP::Room::Pose& pose,
                                            const SushiDSP::room::CabinetGeometry& geometry,
                                            std::uint32_t driver, double in_front_m,
                                            double aside_m, double above_m)
    {
        const Point3 at = on_baffle(pose, geometry.driver_left_m(driver) + aside_m,
                                    geometry.driver_up_m(driver) + above_m);
        // The capsule looks at the box, so behind it along the cabinet's forward.
        const double turned = in_front_m < 0.0 ? 0.0 : K_PI;
        const double facing = std::remainder(pose.yaw_rad + turned, 2.0 * K_PI);
        return SushiDSP::Room::Pose{{at.x + std::cos(pose.yaw_rad) * in_front_m,
                                     at.y + std::sin(pose.yaw_rad) * in_front_m, at.z},
                                    facing};
    }

    double way_from_box(double in_front_m, double depth_m) noexcept
    {
        return in_front_m >= 0.0 ? in_front_m : std::min(in_front_m + depth_m, 0.0);
    }

    double way_from_baffle(double from_box_m, double depth_m) noexcept
    {
        return from_box_m >= 0.0 ? from_box_m : from_box_m - depth_m;
    }
} // namespace ui
