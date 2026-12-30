/**************************************************************************/
/* rig_editor.hpp                                                         */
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
 * @file rig_editor.hpp
 * @brief Declares the edits a person makes to a rig: gear, chain type and rooms.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "chain_edits.hpp"
#include "audio_files.hpp"
#include "gear_catalogue.hpp"
#include "mixer_desk.hpp"
#include "rig_controller.hpp"
#include "rig_topology.hpp"
#include "room_edits.hpp"
#include "topology_applier.hpp"

/// @brief Holds the chain of the rig on show, the selected slot and the copied settings, and runs
/// every edit of them. A refused edit leaves the rig as it was and its reason in error(). Every
/// call but the constructor needs a rig open()ed before it. GUI thread only.
class RigEditor final : public ChainEdits, public RoomEdits, public MixerDesk
{
    public:
        using SlotId = RigController::SlotId;

        /// @brief Binds the editor to the impulse response a new cabinet starts with.
        /// @param default_cabinet_path The file; a cabinet passes the raw sound when it cannot be
        /// read.
        /// @param files Tells whether that file is there; it outlives the editor.
        explicit RigEditor(
            std::string default_cabinet_path,
            const SushiDSP::host::AudioFiles& files = SushiDSP::host::disk_audio_files());

        /// @brief Takes a rig over: its recorded shape, or its slots as one path when it has none.
        /// @param rig The rig every later edit goes to; it outlives them.
        /// @return A line to show the person, or "" when there is nothing to say.
        std::string open(RigController& rig);

        /// @brief Gives an empty rig an overdrive, an amplifier and a cabinet to start from.
        void place_starter_gear();

        /// @brief Reads the hidden slots: the mixer's and the rooms'.
        const HiddenSlots& hidden() const noexcept;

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

        std::size_t room_count() const override;
        SlotId room_slot(std::size_t room) const override;
        SushiDSP::Room::Arrangement room(std::size_t room) const override;
        const SushiDSP::room::RoomHost* room_node(std::size_t room) const override;
        void arrange_room(std::size_t room,
                          const SushiDSP::Room::Arrangement& arrangement) override;
        bool move_cabinet(std::size_t lane, std::size_t room) override;
        std::optional<SlotId> add_microphone(std::size_t room) override;

        std::vector<ui::MixerGroup> strips() const override;
        bool is_switched_off(SlotId slot) const override;
        void set_switched_off(SlotId slot, bool switched_off) override;
        float take_strip_peak(SlotId strip) override;
        void remove_microphone(SlotId microphone) override;
        void rewire() override;

    private:
        /// @brief Runs an edit and records its refusal.
        /// @return True when the edit went through.
        bool attempt(const std::function<void()>& edit);

        /// @brief Creates gear in the rig for a running edit, with the default impulse response
        /// when it is a cabinet.
        SlotId create(const std::string& product, RigTransaction& edit) const;

        /// @brief Gives the cabinet in a slot a shipped box.
        /// @throws std::runtime_error when the slot stands in no room or the room refuses the box.
        void fit_cabinet(SlotId slot, SushiDSP::room::CabinetKind kind);

        /// @brief Finds the room node a cabinet stands in.
        std::optional<SlotId> room_of(SlotId cabinet) const;

        std::string default_cabinet_path_;
        const SushiDSP::host::AudioFiles& files_;
        RigController* rig_ = nullptr;
        RigTopology topology_;
        TopologyApplier applier_;
        std::optional<SlotId> selected_;
        std::string error_;
        std::string copied_product_;
        std::map<std::string, float> copied_values_;
};
