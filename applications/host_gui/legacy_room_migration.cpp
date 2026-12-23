/**************************************************************************/
/* legacy_room_migration.cpp                                              */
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
 * @file legacy_room_migration.cpp
 * @brief Implements the turning of an old preset's room into a rig's first room.
 * @author Mustafa Garip & Sushi Systems
 */

#include "legacy_room_migration.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>

#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "host_gui_log_category.hpp"

using RoomArrangement = SushiDSP::Room::Arrangement;
using SushiDSP::Room::MicrophonePlacement;

void migrate_legacy_room(const LegacyRoom& legacy, TopologyApplier& applier, RigTopology& topology,
                         RigController& rig)
{
    if (applier.hidden().rooms.empty())
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "the preset's room was dropped: the rig holds no gear to stand in it");
        return;
    }
    if (!legacy.ears)
    {
        applier.add_microphone(topology, rig, 0);
    }

    const RoomSlots& room = applier.hidden().rooms.front();
    RoomArrangement arrangement = rig.room_arrangement(*room.room);
    arrangement.set_shell(legacy.scene);
    arrangement.set_listener({legacy.scene.listener_position, legacy.scene.listener_yaw_rad});
    const bool has_cabinet = !arrangement.sources().empty();
    if (has_cabinet)
    {
        const std::uint64_t cabinet = arrangement.sources().front().id;
        arrangement.move_source(cabinet,
                                {legacy.scene.source_position, legacy.scene.source_yaw_rad});
        arrangement.set_source_cabinet(cabinet, legacy.scene.cabinet);
    }
    if (!legacy.ears)
    {
        const MicrophoneSlots& microphone = room.microphones.back();
        rig.set_parameter(microphone.microphone, "pattern",
                          static_cast<float>(static_cast<int>(legacy.scene.microphone_pattern)));
        MicrophonePlacement placement;
        placement.id = microphone.microphone;
        placement.pose = {legacy.scene.microphone_position, legacy.scene.microphone_yaw_rad};
        placement.pattern = legacy.scene.microphone_pattern;
        placement.proximity = legacy.scene.microphone_proximity;
        arrangement.update_microphone(placement);
        // A centred strip is 3 dB down a side; the old microphone was at full level on both.
        rig.set_parameter(microphone.strip, "level", legacy.level_db + 3.0103f);
    }
    std::string reason;
    if (!rig.set_room_arrangement(*room.room, arrangement, reason))
    {
        throw std::runtime_error(reason);
    }
    if (legacy.ears)
    {
        rig.set_parameter(*room.listener_strip, "level", legacy.level_db);
    }

    // The old chain ended in the room, so the room was all it sounded like.
    const HiddenSlots& hidden = applier.hidden();
    for (std::size_t input = 0; has_cabinet && input < hidden.amp_bus_feeders.size(); ++input)
    {
        if (hidden.cabinet_bus == hidden.amp_bus_feeders[input])
        {
            rig.set_parameter(*hidden.amp_bus, ("mute_" + std::to_string(input)).c_str(), 1.0f);
        }
    }
    if (has_cabinet && legacy.ears)
    {
        rig.set_switched_off(*room.listener_strip, false);
    }

    SD_LOG_INFO(K_HOST_GUI_LOG_CATEGORY,
                "migrated the preset's room into the rig's first room: {} as its receiver, level "
                "{} dB on that strip, the cabinets' direct sound {}",
                legacy.ears ? "the listener" : "one microphone", legacy.level_db,
                has_cabinet ? "muted" : "left on, because the rig holds no cabinet for the room");
    if (legacy.mix < 1.0f)
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "the preset's room mix of {} was not carried over: a room has no dry path, and "
                    "the cabinet strips now hold the direct signal",
                    legacy.mix);
    }
}
