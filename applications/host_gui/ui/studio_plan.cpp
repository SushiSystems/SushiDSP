/**************************************************************************/
/* studio_plan.cpp                                                        */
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
 * @file studio_plan.cpp
 * @brief Implements the places of the rooms and the walls' hold on what stands in them.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/studio_plan.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "ui/furnishing_list.hpp"
#include "ui/scene_interaction.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the least gap between two rooms, in metres.
        constexpr double K_GAP = 1.4;

        /// @brief Keeps one coordinate between two walls.
        double between_walls(double value, double span) noexcept
        {
            return std::clamp(value, K_SCENE_WALL_MARGIN,
                              std::max(K_SCENE_WALL_MARGIN, span - K_SCENE_WALL_MARGIN));
        }

        /// @brief Returns a pose brought inside the walls.
        SushiDSP::Room::Pose inside(SushiDSP::Room::Pose pose, const SushiDSP::room::Vec3& size)
        {
            pose.position.x = between_walls(pose.position.x, size.x);
            pose.position.y = between_walls(pose.position.y, size.y);
            pose.position.z = between_walls(pose.position.z, size.z);
            return pose;
        }

        /// @brief Returns the screen rectangle round every room on show, or nullopt when a corner
        /// is behind the camera.
        std::optional<Rect> screen_bounds(const StudioPlan& plan, const SceneCamera& camera)
        {
            const SceneCamera::View view = camera.view();
            Vec2 low{1.0e9f, 1.0e9f};
            Vec2 high{-1.0e9f, -1.0e9f};
            for (const StudioPlan::Place& place : plan.places)
            {
                for (unsigned corner = 0; corner < 8u; ++corner)
                {
                    const SceneCamera::Projection seen = view.project(
                        {place.origin.x + ((corner & 1u) != 0u ? place.size.x : 0.0),
                         place.origin.y + ((corner & 2u) != 0u ? place.size.y : 0.0),
                         (corner & 4u) != 0u ? place.size.z : 0.0});
                    if (!seen.visible)
                    {
                        return std::nullopt;
                    }
                    low = {std::min(low.x, seen.screen.x), std::min(low.y, seen.screen.y)};
                    high = {std::max(high.x, seen.screen.x), std::max(high.y, seen.screen.y)};
                }
            }
            return Rect{low.x, low.y, high.x - low.x, high.y - low.y};
        }

        /// @brief Finds the nearest distance from which the rooms are no larger than a frame.
        double distance_to_fit(const StudioPlan& plan, SceneCamera camera, const Rect& frame)
        {
            constexpr int K_HALVINGS = 24;
            const Point3 target = camera.target();
            double near = SceneCamera::K_MIN_DISTANCE;
            double far = SceneCamera::K_MAX_DISTANCE;
            for (int step = 0; step < K_HALVINGS; ++step)
            {
                const double middle = 0.5 * (near + far);
                camera.look_at(target, middle);
                const std::optional<Rect> bounds = screen_bounds(plan, camera);
                const bool fits =
                    bounds.has_value() && bounds->w <= frame.w && bounds->h <= frame.h;
                (fits ? far : near) = middle;
            }
            return far;
        }
    } // namespace

    StudioPlan plan_studio(const std::vector<SushiDSP::Room::Arrangement>& rooms,
                           std::optional<std::size_t> only)
    {
        StudioPlan plan;
        double left = 0.0;
        double deepest = 0.0;
        double highest = 0.0;
        for (std::size_t room = 0; room < rooms.size(); ++room)
        {
            if (only.has_value() && *only != room)
            {
                continue;
            }
            const SushiDSP::room::Vec3& size = rooms[room].shell().dimensions;
            plan.places.push_back({room, {left, 0.0, 0.0}, size});
            deepest = std::max(deepest, size.y);
            highest = std::max(highest, size.z);
            left += size.x + std::max(K_GAP, 0.12 * size.x);
        }
        if (plan.places.empty())
        {
            return plan;
        }
        const double width = plan.places.back().origin.x + plan.places.back().size.x;
        for (StudioPlan::Place& place : plan.places)
        {
            place.origin.y = 0.5 * (deepest - place.size.y);
        }
        plan.centre = {0.5 * width, 0.5 * deepest, 0.34 * highest};
        plan.reach_m = 0.5 * std::sqrt(width * width + deepest * deepest + highest * highest);
        return plan;
    }

    SceneCamera framed(const StudioPlan& plan, SceneCamera camera, const Rect& frame)
    {
        // Sliding the target changes the size a little, so both are settled in turn.
        constexpr int K_ROUNDS = 6;
        camera.look_at(plan.centre, camera.distance());
        for (int round = 0; round < K_ROUNDS; ++round)
        {
            camera.look_at(camera.target(), distance_to_fit(plan, camera, frame));
            const std::optional<Rect> bounds = screen_bounds(plan, camera);
            const Point3 target = camera.target();
            Point3 wanted;
            Point3 found;
            if (!bounds.has_value() ||
                !camera.unproject_onto_plane(frame.centre(), target.z, wanted) ||
                !camera.unproject_onto_plane(bounds->centre(), target.z, found))
            {
                break;
            }
            camera.look_at({target.x + found.x - wanted.x, target.y + found.y - wanted.y, target.z},
                           camera.distance());
        }
        camera.look_at(camera.target(), distance_to_fit(plan, camera, frame));
        return camera;
    }

    std::optional<std::size_t> room_at(const StudioPlan& plan, const Point3& point) noexcept
    {
        for (const StudioPlan::Place& place : plan.places)
        {
            const double x = point.x - place.origin.x;
            const double y = point.y - place.origin.y;
            if (x >= 0.0 && x <= place.size.x && y >= 0.0 && y <= place.size.y)
            {
                return place.room;
            }
        }
        return std::nullopt;
    }

    void keep_inside(SushiDSP::Room::Arrangement& arrangement)
    {
        SushiDSP::room::RoomScene shell = arrangement.shell();
        const SushiDSP::room::Vec3 size = shell.dimensions;
        arrangement.set_listener(inside(arrangement.listener(), size));
        const std::vector<SushiDSP::Room::SourcePlacement> sources = arrangement.sources();
        for (const SushiDSP::Room::SourcePlacement& source : sources)
        {
            arrangement.move_source(source.id, inside(source.pose, size));
        }
        const std::vector<SushiDSP::Room::MicrophonePlacement> microphones =
            arrangement.microphones();
        for (SushiDSP::Room::MicrophonePlacement microphone : microphones)
        {
            microphone.pose = inside(microphone.pose, size);
            arrangement.update_microphone(microphone);
        }
        for (std::uint32_t index = 0; index < shell.furnishing_count; ++index)
        {
            if (shell.furnishings[index].placed)
            {
                place_furnishing(shell, index, shell.furnishings[index].x_m,
                                 shell.furnishings[index].y_m);
            }
        }
        arrangement.set_shell(shell);
    }
} // namespace ui
