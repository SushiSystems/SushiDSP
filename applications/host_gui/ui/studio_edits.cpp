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

#include <cstdint>

#include "ui/furnishing_list.hpp"

namespace ui
{
    void move_into(RoomEdits& rooms, StudioSelection& selection, SushiDSP::room::RoomKind kind)
    {
        if (selection.room >= rooms.room_count())
        {
            return;
        }
        SushiDSP::Room::Arrangement arrangement = rooms.room(selection.room);
        SushiDSP::Room::move_into(arrangement, SushiDSP::room::room_preset(kind).scene());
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
        SushiDSP::Room::Arrangement arrangement = rooms.room(selection.room);
        SushiDSP::room::RoomScene shell = arrangement.shell();
        if (!add_furnishing(shell, item, default_furnishing_quantity(item)))
        {
            return;
        }
        const std::uint32_t added = shell.furnishing_count - 1u;
        place_furnishing(shell, added, 0.5 * shell.dimensions.x, 0.5 * shell.dimensions.y);
        arrangement.set_shell(shell);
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
