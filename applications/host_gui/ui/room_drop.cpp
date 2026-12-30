/**************************************************************************/
/* room_drop.cpp                                                          */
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
 * @file room_drop.cpp
 * @brief Implements where a load dropped into the studio lands and puts it down.
 * @author Mustafa Garip
 */

#include "ui/room_drop.hpp"

#include "ui/studio_edits.hpp"

namespace ui
{
    namespace
    {
        namespace Room = SushiDSP::Room;
        using SushiDSP::room::FurnitureId;
        using SushiDSP::room::MicrophoneKind;

        /// @brief Returns the height a microphone is put down at: the first cabinet's.
        double height_of(const Room::Arrangement& room, MicrophoneKind)
        {
            constexpr double K_EMPTY_ROOM_M = 1.0;
            return room.sources().empty() ? K_EMPTY_ROOM_M
                                          : room.sources().front().pose.position.z;
        }

        /// @brief Returns the height a furnishing is put down at: the floor.
        double height_of(const Room::Arrangement&, FurnitureId)
        {
            return 0.0;
        }

        /// @brief Tells whether a room has a free place for a microphone: always.
        bool takes(const Room::Arrangement&, MicrophoneKind)
        {
            return true;
        }

        /// @brief Tells whether a room has a free place for a furnishing.
        bool takes(const Room::Arrangement& room, FurnitureId)
        {
            return room.shell().furnishing_count <
                   SushiDSP::room::RoomScene::K_MAX_FURNISHINGS;
        }

        /// @brief Puts a microphone down.
        void put(RoomEdits& rooms, StudioSelection& selection, MicrophoneKind kind,
                 const Point3& at)
        {
            put_microphone(rooms, selection, kind, at);
        }

        /// @brief Puts a furnishing down.
        void put(RoomEdits& rooms, StudioSelection& selection, FurnitureId item, const Point3& at)
        {
            put_furniture(rooms, selection, item, at);
        }
    } // namespace

    std::optional<RoomSpot> spot_under(const StudioStage& stage, Vec2 pointer,
                                       const RoomLoad& load)
    {
        for (const StudioPlan::Place& place : stage.plan().places)
        {
            const SushiDSP::Room::Arrangement& room = stage.rooms()[place.room];
            const double height = std::visit(
                [&room](auto held)
                {
                    return height_of(room, held);
                },
                load);
            const bool is_free = std::visit(
                [&room](auto held)
                {
                    return takes(room, held);
                },
                load);
            Point3 at;
            if (stage.camera().unproject_onto_plane(pointer, height, at) && is_free &&
                room_at(stage.plan(), at) == place.room)
            {
                return RoomSpot{place.room,
                                {at.x - place.origin.x, at.y - place.origin.y, at.z}};
            }
        }
        return std::nullopt;
    }

    void put_down(RoomEdits& rooms, StudioSelection& selection, const RoomLoad& load,
                  const RoomSpot& spot)
    {
        selection.room = spot.room;
        std::visit(
            [&](auto held)
            {
                put(rooms, selection, held, spot.at);
            },
            load);
    }
} // namespace ui
