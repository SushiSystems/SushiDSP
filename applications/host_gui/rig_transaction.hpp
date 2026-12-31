/**************************************************************************/
/* rig_transaction.hpp                                                    */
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
 * @file rig_transaction.hpp
 * @brief Declares the record of a rig edit that can be undone while it runs.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>
#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "rig_controller.hpp"

/// @brief Edits a rig without publishing and records every edit, so that a failed one can be taken
/// back. It starts from the rig as it stands. GUI thread only.
class RigTransaction
{
    public:
        using SlotId = RigController::SlotId;

        /// @brief Maps the slots a roll back built again to the ids they carry now.
        using Renames = std::map<SlotId, SlotId>;

        /// @brief Records the edges and the rooms of a rig, which outlives the transaction.
        explicit RigTransaction(RigController& rig);

        /// @brief Reads the rig, with the edits made so far.
        const RigController& rig() const noexcept;

        /// @brief Adds an unconnected slot.
        SlotId add(const std::string& descriptor_id);

        /// @brief Adds an unconnected slot from a snapshot.
        SlotId restore(const SlotSnapshot& snapshot);

        /// @brief Installs a cabinet's recipe in a slot this transaction added.
        /// @param reason_out Receives why it was refused.
        bool set_cabinet(SlotId slot, const SushiDSP::CabinetDesign& design,
                         std::string& reason_out);

        /// @brief Switches off a slot this transaction added.
        void switch_off(SlotId slot);

        /// @brief Removes a slot; one that is not live is ignored.
        void remove(SlotId slot);

        /// @brief Writes a parameter of a slot.
        void write(SlotId slot, const std::string& name, float value);

        /// @brief Replaces a room's arrangement.
        /// @throws std::runtime_error with the room's reason when it refuses.
        void arrange(SlotId room, const SushiDSP::Room::Arrangement& arrangement);

        /// @brief Replaces every edge of the rig.
        void connect(const std::vector<SlotGraph::EdgeRecord>& edges);

        /// @brief Sets the host channel a slot reads when nothing feeds it.
        void set_input_channel(SlotId slot, std::uint32_t channel);

        /// @brief Returns a room's arrangement from before the transaction, or nullptr for a room
        /// it added.
        const SushiDSP::Room::Arrangement* room_before(SlotId room) const;

        /// @brief Finds a cabinet in the rooms from before.
        const SushiDSP::Room::SourcePlacement* cabinet_before(SlotId cabinet) const;

        /// @brief Finds a microphone in the rooms from before.
        const SushiDSP::Room::MicrophonePlacement* microphone_before(SlotId microphone) const;

        /// @brief Takes every edit back and publishes the rig as it was.
        /// @return The new ids of the slots that had to be built again.
        Renames roll_back();

    private:
        RigController& rig_;
        std::vector<SlotGraph::EdgeRecord> edges_;
        std::vector<SlotId> added_;
        std::vector<std::pair<SlotId, SlotSnapshot>> removed_;
        std::vector<std::tuple<SlotId, std::string, float>> parameters_;
        std::vector<std::pair<SlotId, SushiDSP::Room::Arrangement>> rooms_;
};
