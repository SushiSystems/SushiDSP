/**************************************************************************/
/* edited_rig.hpp                                                         */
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
 * @file edited_rig.hpp
 * @brief Holds an edited rig with the starter gear, for the views that show one.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <optional>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "gear_catalogue.hpp"
#include "package_shelf.hpp"
#include "rig_editor.hpp"
#include "room_shelf.hpp"
#include "text_files.hpp"
#include "ui/directory_listing.hpp"

namespace TestSupport
{
    /// @brief Holds a rig with a bypassed overdrive, an amplifier and a cabinet in a room that
    /// renders nothing, the editor the views work it through, and
    /// empty shelves for gear and for rooms.
    class EditedRig : public RigProductsInMemoryRoomFiles
    {
        protected:
            using SlotId = RigEditor::SlotId;

            EditedRig()
                : rig_(rig({48000.0, 64, 2})),
                  editor_(add_wav("recorded.wav", {0.5f, 0.25f}, 48000.0), files())
            {
                editor_.open(rig_);
                editor_.place_starter_gear();
            }

            /// @brief Returns the slot at a place of a stage.
            SlotId slot_in(StageKind kind, std::size_t index = 0) const
            {
                return chain_.topology().stage({kind, 0}).at(index);
            }

            /// @brief Returns the catalogue entry of a product.
            static const GearItem& gear(const char* product,
                                        std::optional<StockCabinet> cabinet = std::nullopt)
            {
                return gear_catalogue().at(find_gear(product, cabinet).value());
            }

            RigController rig_;
            RigEditor editor_;
            ChainEdits& chain_ = editor_.chain();
            CabinetOffers& cabinets_ = editor_.cabinets();
            RoomEdits& rooms_ = editor_.rooms();
            MixerDesk& mixer_ = editor_.mixer();
            SushiDSP::host::InMemoryTextFiles shelf_files_;
            ui::InMemoryDirectorySource shelf_folder_;
            PackageShelf shelf_{"addons", shelf_files_, shelf_folder_};
            RoomShelf saved_rooms_{"rooms", shelf_files_, shelf_folder_};
    };
} // namespace TestSupport
