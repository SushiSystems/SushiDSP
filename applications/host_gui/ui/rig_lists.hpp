/**************************************************************************/
/* rig_lists.hpp                                                          */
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
 * @file rig_lists.hpp
 * @brief Declares the lists beside the rig and what a choice in each does.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <optional>
#include <vector>

#include "cabinet_desk.hpp"
#include "chain_edits.hpp"
#include "gear_desk.hpp"
#include "package_shelf.hpp"
#include "room_edits.hpp"
#include "room_shelf.hpp"
#include "slot_settings.hpp"
#include "ui/canvas.hpp"
#include "ui/gear_list.hpp"
#include "ui/gear_selector.hpp"
#include "ui/geometry.hpp"
#include "ui/microphone_list.hpp"
#include "ui/notice.hpp"
#include "ui/page.hpp"
#include "ui/room_list.hpp"

namespace ui
{
    class StudioView;

    /// @brief Names every list beside the rig, marks in each what the rig holds, and carries out
    /// what is chosen. A new list is one entry of tabs().
    class RigLists
    {
        public:
            /// @brief Holds what the lists read and change.
            struct Desk
            {
                    ChainEdits& chain;     ///< Holds the chain.
                    RoomEdits& rooms;      ///< Holds the rooms of its cabinets.
                    SlotSettings& slots;   ///< Holds the settings of the slots.
                    CabinetDesk& cabinets; ///< Holds the cabinets' recipes.
                    GearDesk& gears;       ///< Holds what was changed inside the gear.
                    PackageShelf& shelf;   ///< Holds the baked gear.
                    RoomShelf& saved;      ///< Holds the saved rooms.
                    StudioView& studio;    ///< Holds the room and the microphone worked on.
                    Notice& notice;        ///< Shows why a choice was refused.
                    Page& page;            ///< Holds the page on show.
            };

            /// @brief Opens on the amplifiers.
            RigLists();

            /// @brief Forgets the slot the lists turned to, for another rig.
            void reset();

            /// @brief Draws the column and carries out what was chosen in it. It turns to the tab
            /// of newly selected gear.
            void draw(const Canvas& canvas, Vec2 size, const Desk& desk);

        private:
            /// @brief Lists the tabs and their lists for one frame.
            /// @param desk What the lists work on; it outlives the tabs.
            std::vector<SelectorTab> tabs(const Desk& desk);

            GearSelector selector_;
            GearList gear_;
            MicrophoneList microphones_;
            RoomList rooms_;

            /// @brief Holds the slot the column turned to last.
            std::optional<SlotId> shown_;
    };
} // namespace ui
