/**************************************************************************/
/* rig_steps.hpp                                                          */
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
 * @file rig_steps.hpp
 * @brief Declares the steps rig tests build their rigs with.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>
#include <vector>

#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>

#include "rig_controller.hpp"

namespace TestSupport
{
    /// @brief Adds a product to a rig, fed by the slot that was last, and publishes the rig.
    /// @return The new slot.
    inline RigController::SlotId append_slot(RigController& rig, const std::string& product)
    {
        const std::vector<RigController::SlotId> before = rig.slot_order();
        const RigController::SlotId slot = rig.add_node(product, false);
        if (!before.empty())
        {
            rig.connect(before.back(), slot, false);
        }
        rig.publish();
        return slot;
    }

    /// @brief Gives a room the shell, the listener and the first cabinet of a scene.
    /// @param reason Receives why the room refused it.
    /// @return True when the room holds it.
    inline bool set_room_scene(RigController& rig, RigController::SlotId room,
                               const SushiDSP::room::RoomScene& scene, std::string& reason)
    {
        SushiDSP::Room::Arrangement arrangement = rig.room_arrangement(room);
        arrangement.set_shell(scene);
        arrangement.set_listener({scene.listener_position, scene.listener_yaw_rad});
        if (!arrangement.sources().empty())
        {
            const std::uint64_t source = arrangement.sources().front().id;
            arrangement.move_source(source, {scene.source_position, scene.source_yaw_rad});
            arrangement.set_source_cabinet(source, scene.cabinet);
        }
        return rig.set_room_arrangement(room, arrangement, reason);
    }

    /// @brief Reads the scene a room's first cabinet and its listener stand in.
    inline SushiDSP::room::RoomScene room_scene(const RigController& rig,
                                                RigController::SlotId room)
    {
        const SushiDSP::Room::Arrangement arrangement = rig.room_arrangement(room);
        SushiDSP::room::RoomScene scene = arrangement.shell();
        scene.listener_position = arrangement.listener().position;
        scene.listener_yaw_rad = arrangement.listener().yaw_rad;
        if (!arrangement.sources().empty())
        {
            scene.source_position = arrangement.sources().front().pose.position;
            scene.source_yaw_rad = arrangement.sources().front().pose.yaw_rad;
            scene.cabinet = arrangement.sources().front().cabinet;
        }
        return scene;
    }
} // namespace TestSupport
