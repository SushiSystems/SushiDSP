/**************************************************************************/
/* room_picture.cpp                                                       */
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
 * @file room_picture.cpp
 * @brief Implements the small pictures of the shipped rooms.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/room_picture.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

#include <SushiDSP/nodes/room/furniture.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "ui/furniture_model.hpp"
#include "ui/room_model.hpp"
#include "ui/scene_camera.hpp"
#include "ui/scene_painter.hpp"
#include "ui/shell_painter.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the most furnishings a picture shows.
        constexpr std::size_t K_CROWD = 70;

        /// @brief Returns the arrangements of the shipped rooms, built once.
        const std::vector<SushiDSP::Room::Arrangement>& shipped_rooms()
        {
            static const std::vector<SushiDSP::Room::Arrangement> K_ROOMS = []
            {
                std::vector<SushiDSP::Room::Arrangement> rooms;
                for (std::size_t kind = 0; kind < SushiDSP::room::K_ROOM_KIND_COUNT; ++kind)
                {
                    rooms.push_back(SushiDSP::Room::Arrangement::from_scene(
                        SushiDSP::room::room_preset(static_cast<SushiDSP::room::RoomKind>(kind))
                            .scene()));
                }
                return rooms;
            }();
            return K_ROOMS;
        }

        /// @brief Returns a camera whose viewport is a rectangle, above the near corner of a point.
        SceneCamera looking_at(const Canvas& canvas, const Rect& rect, const Point3& target,
                               double distance_m)
        {
            const ImVec2 from = canvas.at({rect.x, rect.y});
            SceneCamera camera;
            camera.set_viewport(Vec2{from.x, from.y},
                                Vec2{rect.w * canvas.scale(), rect.h * canvas.scale()});
            camera.set_field_of_view(0.5);
            camera.set_angles(-0.95, 0.62);
            camera.look_at(target, distance_m);
            return camera;
        }

        /// @brief Keeps what is drawn next inside a rectangle, until the clip is taken off.
        void push_clip(const Canvas& canvas, const Rect& rect)
        {
            canvas.draw()->PushClipRect(canvas.at({rect.x, rect.y}),
                                        canvas.at({rect.x + rect.w, rect.y + rect.h}), true);
        }
    } // namespace

    void draw_room_picture(const Canvas& canvas, const Rect& rect, SushiDSP::room::RoomKind kind)
    {
        draw_room_picture(canvas, rect, shipped_rooms()[static_cast<std::size_t>(kind)]);
    }

    void draw_room_picture(const Canvas& canvas, const Rect& rect,
                           const SushiDSP::Room::Arrangement& arrangement)
    {
        const SushiDSP::room::Vec3& size = arrangement.shell().dimensions;
        const double widest = std::max({size.x, 1.3 * size.y, 2.0 * size.z});
        const SceneCamera camera = looking_at(
            canvas, rect, {0.5 * size.x, 0.5 * size.y, 0.36 * size.z}, 2.35 * widest);
        push_clip(canvas, rect);
        {
            ScenePainter painter(canvas.draw(), camera);
            paint_shell(painter, arrangement.shell(), false);
            std::vector<SceneObject> objects = room_objects(arrangement, {}, K_CROWD);
            painter.objects(objects);
        }
        canvas.draw()->PopClipRect();
    }

    void draw_furniture_picture(const Canvas& canvas, const Rect& rect,
                                SushiDSP::room::FurnitureId item)
    {
        const std::array<float, 3>& box = SushiDSP::room::furniture(item).box_m;
        const double height = static_cast<double>(box[2]);
        const double widest =
            std::max({static_cast<double>(box[0]), static_cast<double>(box[1]), 1.5 * height});
        const SceneCamera camera =
            looking_at(canvas, rect, {0.0, 0.0, 0.5 * height}, 2.6 * widest);
        push_clip(canvas, rect);
        {
            ScenePainter painter(canvas.draw(), camera);
            // Its front looks to +y, away from the camera, until it is turned round.
            constexpr double K_HALF_TURN = 3.14159265358979323846;
            std::vector<SceneObject> objects = {furniture_object(item, {0.0, 0.0, K_HALF_TURN})};
            painter.objects(objects);
        }
        canvas.draw()->PopClipRect();
    }
} // namespace ui
