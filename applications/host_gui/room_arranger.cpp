/**************************************************************************/
/* room_arranger.cpp                                                      */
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
 * @file room_arranger.cpp
 * @brief Implements the placing of cabinets and microphones after an edit of a rig's chain.
 * @author Mustafa Garip & Sushi Systems
 */

#include "room_arranger.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <stdexcept>
#include <string>

#include <SushiDSP/nodes/room/microphone_model.hpp>

namespace
{
    using ui::SlotId;
    using RoomArrangement = SushiDSP::Room::Arrangement;
    using SushiDSP::Room::MicrophonePlacement;
    using SushiDSP::Room::Pose;
    using SushiDSP::Room::SourcePlacement;

    /// @brief Holds how far in front of a cabinet a new microphone stands, in metres.
    constexpr double K_MICROPHONE_DISTANCE_M = 0.3;

    /// @brief Holds how far apart new microphones stand across the cabinet, in metres.
    constexpr double K_MICROPHONE_SPACING_M = 0.15;

    /// @brief Holds the margin a default pose keeps from every wall, in metres.
    constexpr double K_WALL_MARGIN_M = 0.2;

    /// @brief Holds half a turn, the yaw between a cabinet and a microphone that faces it.
    constexpr double K_HALF_TURN_RAD = 3.14159265358979323846;

    /// @brief Keeps a position a margin away from every wall of a room.
    SushiDSP::room::Vec3 inside(const SushiDSP::room::Vec3& position,
                                const SushiDSP::room::Vec3& size)
    {
        const auto keep = [](double value, double span)
        {
            return std::clamp(value, K_WALL_MARGIN_M, span - K_WALL_MARGIN_M);
        };
        return {keep(position.x, size.x), keep(position.y, size.y), keep(position.z, size.z)};
    }

    /// @brief Returns where the cabinet of one lane stands until it is moved: a quarter of the way
    /// along the room and facing down it, the first on the centre line, the others beside it.
    Pose default_cabinet_pose(const SushiDSP::room::RoomScene& shell, std::size_t lane)
    {
        constexpr std::array<double, RigTopology::K_MAX_LANES> K_ACROSS = {0.5, 0.25, 0.75};
        const SushiDSP::room::Vec3& size = shell.dimensions;
        return {inside({0.25 * size.x, K_ACROSS[lane] * size.y, 0.5}, size), 0.0};
    }

    /// @brief Returns where a new microphone stands: in front of a cabinet and facing it, each
    /// further one a step across.
    Pose default_microphone_pose(const SushiDSP::room::RoomScene& shell, const Pose& cabinet,
                                 std::size_t index)
    {
        const double across = K_MICROPHONE_SPACING_M * static_cast<double>(index);
        const double forward_x = std::cos(cabinet.yaw_rad);
        const double forward_y = std::sin(cabinet.yaw_rad);
        const SushiDSP::room::Vec3 position = {
            cabinet.position.x + K_MICROPHONE_DISTANCE_M * forward_x - across * forward_y,
            cabinet.position.y + K_MICROPHONE_DISTANCE_M * forward_y + across * forward_x,
            cabinet.position.z};
        return {inside(position, shell.dimensions), cabinet.yaw_rad + K_HALF_TURN_RAD};
    }

    /// @brief Finds a placement by its identity.
    /// @return The placement, or nullptr when the list does not hold it.
    template <typename Placement>
    const Placement* find_placed(const std::vector<Placement>& placed, SlotId id)
    {
        const auto found = std::find_if(placed.begin(), placed.end(),
                                        [id](const Placement& candidate)
                                        {
                                            return candidate.id == id;
                                        });
        return found != placed.end() ? &*found : nullptr;
    }

    /// @brief Lists the places of a room whose cabinet left the chain.
    std::vector<SourcePlacement> vacated_places(const RigTopology& topology,
                                                const RoomArrangement& before)
    {
        const std::vector<SlotId> active = topology.active_slots();
        std::vector<SourcePlacement> vacated;
        for (const SourcePlacement& source : before.sources())
        {
            if (std::find(active.begin(), active.end(), static_cast<SlotId>(source.id)) ==
                active.end())
            {
                vacated.push_back(source);
            }
        }
        return vacated;
    }

    /// @brief Stands every cabinet of one room.
    /// @throws std::runtime_error when the room refuses one.
    void stand_cabinets(const RigTopology& topology, std::size_t room, const RoomMemory& memory,
                        const RigTransaction& edit, std::vector<SourcePlacement> vacated,
                        RoomArrangement& after)
    {
        const SushiDSP::room::RoomScene shell = after.shell();
        const std::size_t lanes =
            RigTopology::lane_count(topology.chain_type(), StageKind::Cabinet);
        for (std::size_t lane = 0; lane < lanes; ++lane)
        {
            const std::vector<SlotId>& cabinet = topology.stage({StageKind::Cabinet, lane});
            if (cabinet.empty() || topology.cabinet_room(lane) != room)
            {
                continue;
            }
            const SourcePlacement* known = edit.cabinet_before(cabinet.front());
            known = known != nullptr ? known : find_placed(memory.cabinets, cabinet.front());
            SourcePlacement source;
            if (known != nullptr)
            {
                source = *known;
                source.pose.position = inside(source.pose.position, shell.dimensions);
            }
            else if (!vacated.empty())
            {
                // A cabinet that took the place of another stands where that one stood.
                source = vacated.front();
                vacated.erase(vacated.begin());
            }
            else
            {
                source.pose = default_cabinet_pose(shell, lane);
            }
            source.id = cabinet.front();
            std::string reason;
            if (!after.add_source(source, reason))
            {
                throw std::runtime_error(reason);
            }
        }
    }

    /// @brief Stands every microphone of one room, a new one in front of its first cabinet.
    /// @throws std::runtime_error when the room refuses one.
    void stand_microphones(const std::vector<MicrophoneSlots>& microphones,
                           const RoomMemory& memory, const RigTransaction& edit,
                           RoomArrangement& after)
    {
        const SushiDSP::room::RoomScene shell = after.shell();
        const Pose anchor = after.sources().empty() ? default_cabinet_pose(shell, 0)
                                                    : after.sources().front().pose;
        for (std::size_t index = 0; index < microphones.size(); ++index)
        {
            const SlotId slot = microphones[index].microphone;
            const MicrophonePlacement* known = edit.microphone_before(slot);
            known = known != nullptr ? known : find_placed(memory.microphones, slot);
            MicrophonePlacement placement;
            placement.pose = default_microphone_pose(shell, anchor, index);
            if (known != nullptr)
            {
                placement = *known;
                placement.pose.position = inside(placement.pose.position, shell.dimensions);
            }
            placement.id = slot;
            read_microphone_gear(edit.rig(), placement);
            std::string reason;
            if (!after.add_microphone(placement, reason))
            {
                throw std::runtime_error(reason);
            }
        }
    }
} // namespace

void arrange_rooms(const RigTopology& topology, const HiddenSlots& hidden,
                   const RoomMemory& memory, RigTransaction& edit)
{
    for (std::size_t room = 0; room < hidden.rooms.size(); ++room)
    {
        const RoomSlots& slots = hidden.rooms[room];
        const RoomArrangement before = edit.rig().room_arrangement(*slots.room);
        const auto opening = memory.opening.find(room);
        const bool opens = edit.room_before(*slots.room) == nullptr &&
                           opening != memory.opening.end();
        const RoomArrangement& shape = opens ? opening->second : before;
        RoomArrangement after;
        after.set_shell(shape.shell());
        after.set_listener(shape.listener());
        stand_cabinets(topology, room, memory, edit, vacated_places(topology, before), after);
        stand_microphones(slots.microphones, memory, edit, after);
        edit.arrange(*slots.room, after);
    }
}

std::set<SlotId> microphones_at(const RoomArrangement& arrangement, SlotId cabinet)
{
    const auto distance = [](const SourcePlacement& source, const MicrophonePlacement& at)
    {
        const double x = source.pose.position.x - at.pose.position.x;
        const double y = source.pose.position.y - at.pose.position.y;
        const double z = source.pose.position.z - at.pose.position.z;
        return x * x + y * y + z * z;
    };
    std::set<SlotId> result;
    for (const MicrophonePlacement& microphone : arrangement.microphones())
    {
        const auto nearest =
            std::min_element(arrangement.sources().begin(), arrangement.sources().end(),
                             [&](const SourcePlacement& a, const SourcePlacement& b)
                             {
                                 return distance(a, microphone) < distance(b, microphone);
                             });
        if (nearest != arrangement.sources().end() && nearest->id == cabinet)
        {
            result.insert(static_cast<SlotId>(microphone.id));
        }
    }
    return result;
}

void read_microphone_gear(const RigController& rig, MicrophonePlacement& placement)
{
    const int pattern =
        static_cast<int>(rig.get_parameter(placement.id, "pattern") + 0.5f);
    placement.pattern = static_cast<SushiDSP::room::PolarPattern>(std::clamp(pattern, 0, 3));
    placement.proximity = rig.get_parameter(placement.id, "proximity") >= 0.5f;
}
