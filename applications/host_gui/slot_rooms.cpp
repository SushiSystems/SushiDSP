/**************************************************************************/
/* slot_rooms.cpp                                                         */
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
 * @file slot_rooms.cpp
 * @brief Implements the way a room's arrangement and the HRTF set reach the live nodes.
 * @author Mustafa Garip & Sushi Systems
 */

#include "slot_rooms.hpp"

#include <utility>

#include <SushiDSP/foundation/log/log.hpp>
#include <SushiDSP/nodes/room/hrtf_set_loader.hpp>
#include <SushiDSP/nodes/room/starter_scene.hpp>

#include "host_gui_log_category.hpp"

SlotRooms::SlotRooms(double sample_rate, ClockSource clock, SushiDSP::host::HrtfFiles& files)
    : sample_rate_(sample_rate), clock_(clock ? std::move(clock) : ClockSource(&Clock::now)),
      files_(files)
{

}

void SlotRooms::node_built(SlotId slot, SushiDSP::AudioNode& node)
{
    Room& room = rooms_[slot];
    room.is_hosted = dynamic_cast<SushiDSP::room::RoomHost*>(&node) != nullptr;
    room.published_at.reset();
    room.publishes = 0;
}

const SlotRooms::Room* SlotRooms::find(SlotId slot) const
{
    const auto it = rooms_.find(slot);
    return it != rooms_.end() ? &it->second : nullptr;
}

bool SlotRooms::hosts(SlotId slot) const
{
    const Room* const room = find(slot);
    return room != nullptr && room->is_hosted;
}

std::optional<SushiDSP::Room::Arrangement> SlotRooms::stored(SlotId slot) const
{
    const Room* const room = find(slot);
    return room != nullptr ? room->arrangement : std::nullopt;
}

void SlotRooms::store(SlotId slot, const std::optional<SushiDSP::Room::Arrangement>& arrangement)
{
    rooms_[slot].arrangement = arrangement;
}

SushiDSP::Room::Arrangement SlotRooms::arrangement(SlotId slot) const
{
    const std::optional<SushiDSP::Room::Arrangement> held = stored(slot);
    return held.has_value()
               ? *held
               : SushiDSP::Room::Arrangement::from_scene(SushiDSP::room::starter_scene());
}

bool SlotRooms::arrange(SlotId slot, const SushiDSP::Room::Arrangement& arrangement,
                        SushiDSP::room::RoomHost* host, std::string& error_out)
{
    error_out.clear();
    // The arrangement is refused here, on the frame of the drag, not on a later publish.
    if (!arrangement.is_valid(error_out))
    {
        return false;
    }
    Room& room = rooms_[slot];
    room.arrangement = arrangement;
    room.is_pending = true;
    return host == nullptr || publish(room, false, *host, error_out);
}

SushiDSP::room::RoomScene SlotRooms::scene(SlotId slot) const
{
    const SushiDSP::Room::Arrangement arrangement = this->arrangement(slot);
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

bool SlotRooms::set_scene(SlotId slot, const SushiDSP::room::RoomScene& scene,
                          SushiDSP::room::RoomHost* host, std::string& error_out)
{
    error_out.clear();
    if (!scene.is_valid(error_out))
    {
        return false;
    }
    SushiDSP::Room::Arrangement arrangement = this->arrangement(slot);
    arrangement.set_shell(scene);
    arrangement.set_listener({scene.listener_position, scene.listener_yaw_rad});
    if (!arrangement.sources().empty())
    {
        arrangement.move_source(arrangement.sources().front().id,
                                {scene.source_position, scene.source_yaw_rad});
        arrangement.set_source_cabinet(arrangement.sources().front().id, scene.cabinet);
    }
    return arrange(slot, arrangement, host, error_out);
}

std::size_t SlotRooms::publishes(SlotId slot) const
{
    const Room* const room = find(slot);
    return room != nullptr ? room->publishes : 0u;
}

bool SlotRooms::publish(Room& room, bool force, SushiDSP::room::RoomHost& host,
                        std::string& error_out)
{
    if (!room.is_pending || !room.arrangement.has_value())
    {
        return true;
    }
    const Clock::time_point now = clock_();
    if (!force && room.published_at.has_value())
    {
        const std::chrono::duration<double> since = now - *room.published_at;
        if (since.count() < 1.0 / K_PUBLISH_HZ)
        {
            return true;
        }
    }
    room.is_pending = false;
    room.published_at = now;
    ++room.publishes;
    return host.set_arrangement(*room.arrangement, error_out);
}

void SlotRooms::restore(SlotId slot, SushiDSP::AudioNode& node)
{
    auto* const host = dynamic_cast<SushiDSP::room::RoomHost*>(&node);
    if (host == nullptr)
    {
        return;
    }
    if (!hrtf_.empty())
    {
        const SushiDSP::room::HrtfStatus status = host->set_hrtf(hrtf_);
        if (status != SushiDSP::room::HrtfStatus::Installed)
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "the room of slot {} refused the HRTF set: {}; it keeps the HRTF it "
                        "had",
                        slot, SushiDSP::room::hrtf_status_text(status));
        }
    }
    Room& room = rooms_[slot];
    if (!room.arrangement.has_value())
    {
        room.arrangement = host->arrangement();
        return;
    }
    std::string reason;
    room.is_pending = true;
    if (!publish(room, true, *host, reason))
    {
        // A stored arrangement the fresh node refuses is dropped for the node's own.
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "the room of slot {} refused its stored arrangement: {}; the slot takes the "
                    "node's own arrangement",
                    slot, reason);
        room.arrangement = host->arrangement();
    }
}

void SlotRooms::reclaim(SlotId slot, SushiDSP::AudioNode& node)
{
    auto* const host = dynamic_cast<SushiDSP::room::RoomHost*>(&node);
    if (host == nullptr)
    {
        return;
    }
    host->reclaim_rooms();
    Room& room = rooms_[slot];
    std::string reason;
    if (publish(room, false, *host, reason))
    {
        room.is_failing = false;
        return;
    }
    if (!room.is_failing)
    {
        room.is_failing = true;
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "slot {} could not publish its pending room scene: {}; the publish is "
                    "retried each frame and this line is the only record of the streak",
                    slot, reason);
    }
}

bool SlotRooms::load_hrtf(const std::string& path, const LiveRooms& rooms, std::string& error_out)
{
    error_out.clear();
    SushiDSP::room::HrtfSet set;
    std::vector<unsigned char> bytes;
    std::string read_error;
    const bool read_ok = files_.read(path, bytes, read_error);
    if (!read_ok)
    {
        error_out = "HrtfSetLoader: " + read_error;
        SD_LOG_ERROR(K_HOST_GUI_LOG_CATEGORY, "{}; the HRTF set is not loaded", error_out);
    }
    if (!read_ok ||
        !SushiDSP::room::HrtfSetLoader::decode(bytes, path, sample_rate_, set, error_out))
    {
        hrtf_ = SushiDSP::room::HrtfSet{};
        hrtf_path_.clear();
        for (const auto& [slot, host] : rooms)
        {
            static_cast<void>(host->set_hrtf(SushiDSP::room::HrtfSet{}));
        }
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "the HRTF set '{}' did not load ({}); {} live room(s) went back to the "
                    "spherical-head fallback",
                    path, error_out, rooms.size());
        return false;
    }

    hrtf_ = std::move(set);
    hrtf_path_ = path;
    bool every_room_took_it = true;
    for (const auto& [slot, host] : rooms)
    {
        const SushiDSP::room::HrtfStatus status = host->set_hrtf(hrtf_);
        if (status != SushiDSP::room::HrtfStatus::Installed)
        {
            every_room_took_it = false;
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "the room of slot {} refused the HRTF set '{}': {}; it keeps the HRTF "
                        "it had",
                        slot, path, SushiDSP::room::hrtf_status_text(status));
        }
    }
    if (!every_room_took_it)
    {
        error_out = "a room refused the HRTF set '" + path + "'";
    }
    return every_room_took_it;
}

const std::string& SlotRooms::hrtf_path() const noexcept
{
    return hrtf_path_;
}

void SlotRooms::forget(SlotId slot)
{
    rooms_.erase(slot);
}

void SlotRooms::clear()
{
    rooms_.clear();
}
