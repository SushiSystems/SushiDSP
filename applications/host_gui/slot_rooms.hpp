/**************************************************************************/
/* slot_rooms.hpp                                                         */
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
 * @file slot_rooms.hpp
 * @brief Declares the arrangements of a rig's rooms and the pace they reach their nodes at.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/nodes/room/hrtf_set.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_host.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>

#include "hrtf_files.hpp"
#include "slot_store.hpp"

/// @brief Holds what every room slot renders and the HRTF set they share, and hands both to the
/// live nodes. Control thread only.
class SlotRooms
{
    public:
        using SlotId = SlotStore::SlotId;

        /// @brief Names where the publish interval reads the time; tests inject their own.
        using ClockSource = std::function<std::chrono::steady_clock::time_point()>;

        /// @brief Lists live room nodes under their slots.
        using LiveRooms = std::vector<std::pair<SlotId, SushiDSP::room::RoomHost*>>;

        /// @brief Bounds how many arrangements a second one room takes; a drag inside
        /// 1 / K_PUBLISH_HZ of the last publish keeps the newest one for reclaim() to publish.
        static constexpr double K_PUBLISH_HZ = 30.0;

        /// @brief Binds the rooms to the rate the HRTF set is resampled to.
        /// @param clock Returns the present time; empty reads the steady clock.
        /// @param files Reads the HRTF asset; it outlives the rooms.
        SlotRooms(double sample_rate, ClockSource clock, SushiDSP::host::HrtfFiles& files);

        /// @brief Records whether the node a slot was just built as renders a room, and restarts
        /// its publish interval.
        void node_built(SlotId slot, SushiDSP::AudioNode& node);

        /// @brief Reports whether the node a slot was last built as renders a room.
        bool hosts(SlotId slot) const;

        /// @brief Returns the arrangement a slot was given, or nullopt for none.
        std::optional<SushiDSP::Room::Arrangement> stored(SlotId slot) const;

        /// @brief Keeps an arrangement for the node a slot is built as next.
        void store(SlotId slot, const std::optional<SushiDSP::Room::Arrangement>& arrangement);

        /// @brief Returns the arrangement a slot was given, or the bare starter room.
        SushiDSP::Room::Arrangement arrangement(SlotId slot) const;

        /// @brief Stores an arrangement and hands it to the live node when the interval allows.
        /// @param host The slot's live room; nullptr keeps the arrangement for the next one.
        /// @param error_out Receives the reason when the arrangement is refused; "" otherwise.
        /// @return True when the arrangement was stored, which needs it to be valid.
        bool arrange(SlotId slot, const SushiDSP::Room::Arrangement& arrangement,
                     SushiDSP::room::RoomHost* host, std::string& error_out);

        /// @brief Returns a slot's shell with the listener's pose and the first cabinet's.
        SushiDSP::room::RoomScene scene(SlotId slot) const;

        /// @brief Replaces the shell, the listener's pose and the first cabinet's pose of a slot's
        /// arrangement, and publishes as arrange() does.
        /// @return True when the scene was stored, which needs it to be valid.
        bool set_scene(SlotId slot, const SushiDSP::room::RoomScene& scene,
                       SushiDSP::room::RoomHost* host, std::string& error_out);

        /// @brief Counts the arrangements handed to a slot's node since it was built.
        std::size_t publishes(SlotId slot) const;

        /// @brief Gives a freshly built node the HRTF set and the slot's arrangement; a slot with
        /// none, or with one the node refuses, takes the node's own.
        void restore(SlotId slot, SushiDSP::AudioNode& node);

        /// @brief Frees what a room node has retired and publishes an arrangement that waits.
        void reclaim(SlotId slot, SushiDSP::AudioNode& node);

        /// @brief Reads an HRTF asset and installs it into every live room; restore() gives it to
        /// the rooms built later. A file that will not load puts every room on its own fallback.
        /// @param error_out Receives the loader's reason on failure; "" otherwise.
        /// @return True when every room took the set.
        bool load_hrtf(const std::string& path, const LiveRooms& rooms, std::string& error_out);

        /// @brief Returns the HRTF asset in place, or "" when every room runs on its fallback.
        const std::string& hrtf_path() const noexcept;

        /// @brief Forgets one slot.
        void forget(SlotId slot);

        /// @brief Forgets every slot; the HRTF set stays.
        void clear();

    private:
        /// @brief Names a moment on the clock the publish interval is measured on.
        using Clock = std::chrono::steady_clock;

        /// @brief Holds one slot's room.
        struct Room
        {
                bool is_hosted = false; ///< Marks a slot whose last built node renders a room.
                std::optional<SushiDSP::Room::Arrangement> arrangement; ///< Holds what it renders.
                bool is_pending = false; ///< Marks an arrangement the node has not taken yet.
                bool is_failing = false; ///< Marks a failed publish whose streak has been logged.
                std::optional<Clock::time_point> published_at; ///< Stamps the last publish.
                std::size_t publishes = 0; ///< Counts the publishes since the node was built.
        };

        /// @brief Finds a slot's room.
        /// @return The room, or nullptr for a slot nothing was recorded for.
        const Room* find(SlotId slot) const;

        /// @brief Hands a room's arrangement to its node when one waits and the interval has run.
        /// @param force True publishes inside the interval as well.
        /// @return False when the node refused it; true when it took it or nothing was due.
        bool publish(Room& room, bool force, SushiDSP::room::RoomHost& host,
                     std::string& error_out);

        double sample_rate_;
        ClockSource clock_;
        SushiDSP::host::HrtfFiles& files_;
        std::unordered_map<SlotId, Room> rooms_;
        SushiDSP::room::HrtfSet hrtf_;
        std::string hrtf_path_;
};
