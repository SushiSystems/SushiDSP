/**************************************************************************/
/* room_editor.hpp                                                        */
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
 * @file room_editor.hpp
 * @brief Declares the edits of the rooms of the rig that is open.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "open_rig.hpp"
#include "room_edits.hpp"

/// @brief Reads and edits the rooms of the rig that is open. GUI thread only.
class RoomEditor final : public RoomEdits
{
    public:
        using SlotId = OpenRig::SlotId;

        /// @brief Binds the editor to a rig, which outlives it.
        explicit RoomEditor(OpenRig& rig);

        RoomEditor(const RoomEditor&) = delete;
        RoomEditor& operator=(const RoomEditor&) = delete;

        std::size_t room_count() const override;
        SlotId room_slot(std::size_t room) const override;
        SushiDSP::Room::Arrangement room(std::size_t room) const override;
        const SushiDSP::room::RoomHost* room_node(std::size_t room) const override;
        void arrange_room(std::size_t room,
                          const SushiDSP::Room::Arrangement& arrangement) override;
        bool move_cabinet(std::size_t lane, std::size_t room) override;
        std::optional<SlotId> add_microphone(std::size_t room) override;

    private:
        OpenRig& open_;
};
