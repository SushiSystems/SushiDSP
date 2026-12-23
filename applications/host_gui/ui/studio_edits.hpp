/**************************************************************************/
/* studio_edits.hpp                                                       */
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
 * @file studio_edits.hpp
 * @brief Declares the edits of the room worked on that the studio's buttons and lists make.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <optional>

#include <SushiDSP/nodes/room/furniture.hpp>
#include <SushiDSP/nodes/room/microphone_model.hpp>
#include <SushiDSP/nodes/room/room_preset.hpp>

#include "room_edits.hpp"
#include "ui/studio_selection.hpp"

namespace ui
{
    /// @brief Moves everything in the selected room into a shipped room. Its furniture is the
    /// shipped room's, so a selected furnishing is let go.
    void move_into(RoomEdits& rooms, StudioSelection& selection, SushiDSP::room::RoomKind kind);

    /// @brief Puts a furnishing in the middle of the selected room and selects it.
    void add_furniture(RoomEdits& rooms, StudioSelection& selection,
                       SushiDSP::room::FurnitureId item);

    /// @brief Adds a microphone to the selected room and selects it.
    void add_microphone(RoomEdits& rooms, StudioSelection& selection);

    /// @brief Gives the selected microphone another capsule; does nothing without one.
    void choose_microphone(RoomEdits& rooms, const StudioSelection& selection,
                           SushiDSP::room::MicrophoneKind kind);

    /// @brief Names the shipped room the selected room is, when it is one.
    std::optional<SushiDSP::room::RoomKind> selected_room_kind(const RoomEdits& rooms,
                                                               const StudioSelection& selection);

    /// @brief Names the selected microphone's capsule.
    std::optional<SushiDSP::room::MicrophoneKind>
    selected_microphone_kind(const RoomEdits& rooms, const StudioSelection& selection);
} // namespace ui
