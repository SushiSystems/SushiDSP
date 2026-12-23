/**************************************************************************/
/* room_preset.hpp                                                        */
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
 * @file room_preset.hpp
 * @brief Declares the shipped rooms: a name and a scene for each.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiDSP/nodes/room/room_scene.hpp>

namespace SushiDSP::room
{
    /// @brief Names each shipped room.
    enum class RoomKind : std::uint8_t
    {
        LivingRoom = 0,
        Garage,
        Bathroom,
        RehearsalRoom,
        Studio,
        Club,
        ConcertHall
    };

    /// @brief Counts the shipped rooms.
    inline constexpr std::size_t K_ROOM_KIND_COUNT = 7;

    /// @brief Holds one shipped room: what a person calls it, one line on what it is, and the
    /// function that builds its scene.
    struct RoomPreset
    {
            /// @brief Names the room on screen.
            const char* name;

            /// @brief Says what the room is made of, in one line.
            const char* description;

            /// @brief Builds the room with a cabinet and a listener standing in it.
            RoomScene (*scene)();
    };

    /// @brief Returns one shipped room.
    const RoomPreset& room_preset(RoomKind kind) noexcept;

    /// @brief Finds the shipped room a shell equals, whatever stands in it and wherever.
    /// @param shell The room to compare.
    /// @param kind Written only when a shipped room matches.
    /// @return true when the shell is a shipped one.
    bool room_kind_of(const RoomScene& shell, RoomKind& kind);
} // namespace SushiDSP::room
