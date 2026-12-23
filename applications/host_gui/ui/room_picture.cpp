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

#include <SushiDSP/nodes/room/room_arrangement.hpp>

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
    } // namespace

    void draw_room_picture(const Canvas& canvas, const Rect& rect, SushiDSP::room::RoomKind kind)
    {
        const SushiDSP::Room::Arrangement& arrangement =
            shipped_rooms()[static_cast<std::size_t>(kind)];
        const SushiDSP::room::Vec3& size = arrangement.shell().dimensions;
        const ImVec2 from = canvas.at({rect.x, rect.y});
        const ImVec2 to = canvas.at({rect.x + rect.w, rect.y + rect.h});
        SceneCamera camera;
        camera.set_viewport(Vec2{from.x, from.y}, Vec2{to.x - from.x, to.y - from.y});
        camera.set_field_of_view(0.5);
        camera.set_angles(-0.95, 0.62);
        const double widest = std::max({size.x, 1.3 * size.y, 2.0 * size.z});
        camera.look_at({0.5 * size.x, 0.5 * size.y, 0.36 * size.z}, 2.35 * widest);
        canvas.draw()->PushClipRect(from, to, true);
        {
            ScenePainter painter(canvas.draw(), camera);
            paint_shell(painter, arrangement.shell(), false);
            std::vector<SceneObject> objects = room_objects(arrangement, {}, K_CROWD);
            painter.objects(objects);
        }
        canvas.draw()->PopClipRect();
    }
} // namespace ui
