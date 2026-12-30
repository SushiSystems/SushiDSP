/**************************************************************************/
/* room_host_scene.hpp                                                    */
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
 * @file room_host_scene.hpp
 * @brief Places a whole scene in a room and reads it back, for tests that think in one scene.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_host.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>

namespace SushiDSP::test
{
    /// @brief Publishes a scene's shell, listener and cabinet, and leaves the microphones alone.
    /// @return False and the reason when the scene or the arrangement is refused.
    inline bool place_scene(room::RoomHost& host, const room::RoomScene& scene, std::string& reason)
    {
        if (!scene.is_valid(reason))
        {
            return false;
        }
        Room::Arrangement next = host.arrangement();
        next.set_shell(scene);
        next.set_listener(Room::Pose{scene.listener_position, scene.listener_yaw_rad});
        const Room::Pose cabinet{scene.source_position, scene.source_yaw_rad};
        if (next.sources().empty())
        {
            next.add_source(Room::SourcePlacement{0u, cabinet, scene.cabinet}, reason);
        }
        else
        {
            next.move_source(next.sources().front().id, cabinet);
            next.set_source_cabinet(next.sources().front().id, scene.cabinet);
        }
        return host.set_arrangement(next, reason);
    }

    /// @brief Returns the shell with the listener's pose and the first cabinet's.
    inline room::RoomScene placed_scene(const room::RoomHost& host)
    {
        const Room::Arrangement arrangement = host.arrangement();
        room::RoomScene scene = arrangement.shell();
        scene.listener_position = arrangement.listener().position;
        scene.listener_yaw_rad = arrangement.listener().yaw_rad;
        if (!arrangement.sources().empty())
        {
            const Room::SourcePlacement& cabinet = arrangement.sources().front();
            scene.source_position = cabinet.pose.position;
            scene.source_yaw_rad = cabinet.pose.yaw_rad;
            scene.cabinet = cabinet.cabinet;
        }
        return scene;
    }
} // namespace SushiDSP::test
