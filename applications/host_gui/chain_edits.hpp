/**************************************************************************/
/* chain_edits.hpp                                                        */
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
 * @file chain_edits.hpp
 * @brief Declares the interface that reads and edits the chain on show.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>
#include <string>

#include "gear_catalogue.hpp"
#include "rig_topology.hpp"
#include "ui/geometry.hpp"

/// @brief Reads and edits the chain on show. A refused edit leaves the chain as it was and its
/// reason in error(). GUI thread only.
class ChainEdits
{
    public:
        virtual ~ChainEdits() = default;

        /// @brief Reads the chain.
        virtual const RigTopology& topology() const noexcept = 0;

        /// @brief Reads why the last edit was refused, or "" when it was not.
        virtual const std::string& error() const noexcept = 0;

        /// @brief Forgets the last refusal.
        virtual void clear_error() noexcept = 0;

        /// @brief Reads the selected slot. While the chosen one is not in the chain, that is the
        /// first amplifier, or the first gear of a chain without one.
        /// @return The slot, or nullopt for an empty chain.
        virtual std::optional<ui::SlotId> selected() const = 0;

        /// @brief Selects a slot, or nothing.
        virtual void select(std::optional<ui::SlotId> slot) noexcept = 0;

        /// @brief Names the catalogue entry a slot holds, or nullopt for gear it does not list.
        virtual std::optional<std::size_t> gear_of(ui::SlotId slot) const = 0;

        /// @brief Places new gear in a stage and selects it.
        virtual void place(const GearItem& gear, const StageAddress& address,
                           std::size_t index) = 0;

        /// @brief Places new gear where a double click means: in the selected gear's stage when
        /// that takes it, else in the first stage that does, else in place of the first of its
        /// kind.
        virtual void add(const GearItem& gear) = 0;

        /// @brief Puts new gear of the same kind in a slot's place and selects it. A cabinet keeps
        /// its slot and its place in the room and takes the new box.
        virtual void exchange(ui::SlotId slot, const GearItem& gear) = 0;

        /// @brief Puts the gear listed before or after a slot's own in its place.
        /// @param step -1 or 1.
        virtual void step_gear(ui::SlotId slot, int step) = 0;

        /// @brief Moves a slot to a place in a stage.
        /// @param index The place among the stage's slots as they stand now.
        virtual void move(ui::SlotId slot, const StageAddress& address, std::size_t index) = 0;

        /// @brief Exchanges the places of two slots of one kind.
        virtual void swap(ui::SlotId first, ui::SlotId second) = 0;

        /// @brief Takes a slot out of the rig.
        virtual void remove(ui::SlotId slot) = 0;

        /// @brief Turns a slot's bypass on or off.
        virtual void toggle_bypass(ui::SlotId slot) = 0;

        /// @brief Copies a slot's settings.
        virtual void copy_settings(ui::SlotId slot) = 0;

        /// @brief Reports whether the copied settings belong to a slot's product.
        virtual bool can_paste_settings(ui::SlotId slot) const = 0;

        /// @brief Writes the copied settings into a slot.
        virtual void paste_settings(ui::SlotId slot) = 0;

        /// @brief Switches the chain type.
        virtual void set_chain_type(ChainType type) = 0;

        /// @brief Moves the point the direct path leaves the chain at.
        virtual void set_di_tap(DiTap tap) = 0;

        /// @brief Reports whether the direct path is muted at the mixer. A chain without one counts
        /// as muted.
        virtual bool is_direct_muted() const = 0;

        /// @brief Mutes the direct path, or lets it be heard again.
        virtual void toggle_direct_mute() = 0;
};
