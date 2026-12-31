/**************************************************************************/
/* studio_edits.cpp                                                       */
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
 * @file studio_edits.cpp
 * @brief Implements the edits of the room worked on.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/studio_edits.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "ui/furnishing_list.hpp"
#include "ui/scene_solids.hpp"
#include "ui/studio_plan.hpp"

namespace ui
{
    namespace
    {
        /// @brief Returns the pose of a microphone put at a point: toward the nearest cone, and out
        /// of the box and no nearer to its baffle than a hand can put it.
        SushiDSP::Room::Pose facing_a_cone(const SushiDSP::Room::Arrangement& arrangement,
                                           const Point3& at, double yaw_rad)
        {
            constexpr double K_NEAREST_M = 0.05;
            constexpr double K_ON_CABINET_M = 0.6;
            const SushiDSP::room::Vec3 place{at.x, at.y, at.z};
            const std::optional<MicrophoneAim> aim = nearest_cone(arrangement, place);
            if (!aim.has_value())
            {
                return {place, yaw_rad};
            }
            const SushiDSP::Room::SourcePlacement& source = arrangement.sources()[aim->source];
            if (aim->in_front_m < K_NEAREST_M && aim->in_front_m > -source.cabinet.depth_m &&
                aim->distance_m < K_ON_CABINET_M)
            {
                const double rim = source.cabinet.cone_radius_m;
                return microphone_on_cone(source.pose, source.cabinet, aim->driver, K_NEAREST_M,
                                          std::clamp(aim->aside_m, -rim, rim),
                                          std::clamp(aim->above_m, -rim, rim));
            }
            const Point3 cone = cone_centre(source.pose, source.cabinet, aim->driver);
            return {place, std::atan2(cone.y - at.y, cone.x - at.x)};
        }
    } // namespace

    void move_into(RoomEdits& rooms, StudioSelection& selection,
                   const SushiDSP::room::RoomScene& scene)
    {
        if (selection.room >= rooms.room_count())
        {
            return;
        }
        SushiDSP::Room::Arrangement arrangement = rooms.room(selection.room);
        SushiDSP::Room::move_into(arrangement, scene);
        rooms.arrange_room(selection.room, arrangement);
        if (selection.item.has_value() && selection.item->kind == SceneItemKind::Furnishing)
        {
            selection.item.reset();
        }
    }

    void add_furniture(RoomEdits& rooms, StudioSelection& selection,
                       SushiDSP::room::FurnitureId item)
    {
        if (selection.room >= rooms.room_count())
        {
            return;
        }
        const SushiDSP::room::Vec3 size = rooms.room(selection.room).shell().dimensions;
        put_furniture(rooms, selection, item, {0.5 * size.x, 0.5 * size.y, 0.0});
    }

    void put_furniture(RoomEdits& rooms, StudioSelection& selection,
                       SushiDSP::room::FurnitureId item, const Point3& at)
    {
        if (selection.room >= rooms.room_count())
        {
            return;
        }
        SushiDSP::Room::Arrangement arrangement = rooms.room(selection.room);
        SushiDSP::room::RoomScene shell = arrangement.shell();
        if (!add_furnishing(shell, item, default_furnishing_quantity(item)))
        {
            return;
        }
        const std::uint32_t added = shell.furnishing_count - 1u;
        place_furnishing(shell, added, at.x, at.y);
        arrangement.set_shell(shell);
        keep_inside(arrangement);
        rooms.arrange_room(selection.room, arrangement);
        selection.item = SceneItem{SceneItemKind::Furnishing, added, {}, 0.0};
    }

    void add_microphone(RoomEdits& rooms, StudioSelection& selection)
    {
        if (const std::optional<SlotId> added = rooms.add_microphone(selection.room))
        {
            selection.item = SceneItem{SceneItemKind::Microphone, *added, {}, 0.0};
        }
    }

    void put_microphone(RoomEdits& rooms, StudioSelection& selection,
                        SushiDSP::room::MicrophoneKind kind, const Point3& at)
    {
        const std::optional<SlotId> added = rooms.add_microphone(selection.room);
        if (!added.has_value())
        {
            return;
        }
        selection.item = SceneItem{SceneItemKind::Microphone, *added, {}, 0.0};
        SushiDSP::Room::Arrangement arrangement = rooms.room(selection.room);
        SushiDSP::Room::MicrophonePlacement microphone = *arrangement.find_microphone(*added);
        microphone.kind = kind;
        microphone.pose = facing_a_cone(arrangement, at, microphone.pose.yaw_rad);
        arrangement.update_microphone(microphone);
        keep_inside(arrangement);
        rooms.arrange_room(selection.room, arrangement);
    }

    void choose_microphone(RoomEdits& rooms, const StudioSelection& selection,
                           SushiDSP::room::MicrophoneKind kind)
    {
        if (!selected_microphone_kind(rooms, selection).has_value())
        {
            return;
        }
        SushiDSP::Room::Arrangement arrangement = rooms.room(selection.room);
        SushiDSP::Room::MicrophonePlacement microphone =
            *arrangement.find_microphone(selection.item->id);
        microphone.kind = kind;
        arrangement.update_microphone(microphone);
        rooms.arrange_room(selection.room, arrangement);
    }

    std::optional<SushiDSP::room::RoomKind> selected_room_kind(const RoomEdits& rooms,
                                                               const StudioSelection& selection)
    {
        SushiDSP::room::RoomKind kind{};
        if (selection.room >= rooms.room_count() ||
            !SushiDSP::room::room_kind_of(rooms.room(selection.room).shell(), kind))
        {
            return std::nullopt;
        }
        return kind;
    }

    std::optional<SushiDSP::room::MicrophoneKind>
    selected_microphone_kind(const RoomEdits& rooms, const StudioSelection& selection)
    {
        if (!selection.item.has_value() || selection.item->kind != SceneItemKind::Microphone ||
            selection.room >= rooms.room_count())
        {
            return std::nullopt;
        }
        const SushiDSP::Room::Arrangement arrangement = rooms.room(selection.room);
        const SushiDSP::Room::MicrophonePlacement* held =
            arrangement.find_microphone(selection.item->id);
        return held != nullptr ? std::optional<SushiDSP::room::MicrophoneKind>(held->kind)
                               : std::nullopt;
    }
} // namespace ui
