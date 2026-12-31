/**************************************************************************/
/* chain_editor.hpp                                                       */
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
 * @file chain_editor.hpp
 * @brief Declares the edits of the gear in the chain that is open.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>

#include "cabinet_fitter.hpp"
#include "chain_edits.hpp"
#include "open_rig.hpp"

/// @brief Edits the gear of the chain that is open and holds the selected slot and the copied
/// settings. GUI thread only.
class ChainEditor final : public ChainEdits
{
    public:
        using SlotId = OpenRig::SlotId;

        /// @brief Binds the editor to a rig and to what fits its cabinets; both outlive it.
        ChainEditor(OpenRig& rig, CabinetFitter& cabinets);

        ChainEditor(const ChainEditor&) = delete;
        ChainEditor& operator=(const ChainEditor&) = delete;

        /// @brief Gives an empty rig an overdrive, an amplifier and a cabinet to start from.
        void place_starter_gear();

        const RigTopology& topology() const noexcept override;
        const std::string& error() const noexcept override;
        void clear_error() noexcept override;
        std::optional<SlotId> selected() const override;
        void select(std::optional<SlotId> slot) noexcept override;
        std::optional<std::size_t> gear_of(SlotId slot) const override;
        void place(const GearItem& gear, const StageAddress& address, std::size_t index) override;
        void add(const GearItem& gear) override;
        void exchange(SlotId slot, const GearItem& gear) override;
        void step_gear(SlotId slot, int step) override;
        void move(SlotId slot, const StageAddress& address, std::size_t index) override;
        void swap(SlotId first, SlotId second) override;
        void remove(SlotId slot) override;
        void toggle_bypass(SlotId slot) override;
        void copy_settings(SlotId slot) override;
        bool can_paste_settings(SlotId slot) const override;
        void paste_settings(SlotId slot) override;
        void set_chain_type(ChainType type) override;
        void set_di_tap(DiTap tap) override;
        bool is_direct_muted() const override;
        void toggle_direct_mute() override;

    private:
        /// @brief Creates gear in the rig for a running edit.
        /// @param cabinet The ready-made cabinet; nullopt for a plain 4x12 or other gear.
        SlotId create(const std::string& product, std::optional<StockCabinet> cabinet,
                      RigTransaction& edit) const;

        /// @brief Finishes placed gear: selects it and has the cabinets follow it.
        /// @param brought The cabinet made for the amplifier, or nullopt.
        void settle(const GearItem& gear, SlotId placed, std::optional<SlotId> brought);

        OpenRig& open_;
        CabinetFitter& cabinets_;
        std::optional<SlotId> selected_;
        std::string copied_product_;
        std::map<std::string, float> copied_values_;
};
