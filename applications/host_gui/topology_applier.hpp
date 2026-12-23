/**************************************************************************/
/* topology_applier.hpp                                                   */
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
 * @file topology_applier.hpp
 * @brief Declares the class that makes a RigController's slots and edges follow a RigTopology.
 * @author Mustafa Garip & Sushi Systems
 * @see docs/design/GUI_UX_REDESIGN/RIG_MODEL.md
 */

#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "resting_stage.hpp"
#include "rig_controller.hpp"
#include "rig_shape.hpp"
#include "rig_topology.hpp"
#include "rig_transaction.hpp"
#include "room_arranger.hpp"

/// @brief Rewires a RigController to match a RigTopology and owns the hidden slots, which are the
/// mixer's strips and buses and the rooms with their microphones, and the paths at rest.
///
/// The hidden slots exist while the topology routes at least one slot. Every edit is one
/// transaction: when it fails, the rig, the topology and this object are as they were. GUI thread
/// only.
class TopologyApplier
{
    public:
        using SlotId = RigController::SlotId;

        /// @brief Changes a topology, making the slots it needs through the running transaction.
        using Change = std::function<void(RigTopology& topology, RigTransaction& edit)>;

        /// @brief Rewires the rig to match the topology and publishes once.
        /// @throws std::runtime_error when the graph does not compile or a room refuses its
        /// arrangement.
        void apply(RigTopology& topology, RigController& rig);

        /// @brief Runs a change of the topology and rewires the rig to match, as one transaction.
        /// @throws std::exception what the change threw, or std::runtime_error as apply() does.
        void edit(RigTopology& topology, RigController& rig, const Change& change);

        /// @brief Switches the chain type. A path that closes is put to rest and comes back as it
        /// was; a path that opens for the first time is a copy of the first one.
        /// @throws std::runtime_error when the type has no place for the first path's effects, or
        /// as apply() does.
        void switch_chain_type(RigTopology& topology, RigController& rig, ChainType type);

        /// @brief Puts a cabinet in another room, with every microphone that stands closest to it.
        /// @param lane The cabinet's lane.
        /// @param room A room that is open, or the topology's room_count() to open one like the
        /// room the cabinet leaves.
        /// @throws std::runtime_error when there is no such room, or as apply() does.
        void move_cabinet(RigTopology& topology, RigController& rig, std::size_t lane,
                          std::size_t room);

        /// @brief Adds a microphone in front of a room's first cabinet.
        /// @return The new microphone's slot.
        /// @throws std::runtime_error when the rig holds no gear or the rooms hold every microphone
        /// they may, or as apply() does.
        SlotId add_microphone(RigTopology& topology, RigController& rig, std::size_t room);

        /// @brief Removes a microphone and its strip.
        /// @throws std::runtime_error when the slot is not a microphone of a room, or as apply()
        /// does.
        void remove_microphone(RigTopology& topology, RigController& rig, SlotId microphone);

        /// @brief Copies every microphone's pattern and proximity switch into its room's
        /// arrangement, without rewiring. Called after one of those parameters changes.
        /// @param error_out Receives the reason when a room refuses the arrangement.
        /// @return False when a room refused.
        bool refresh_rooms(RigController& rig, std::string& error_out) const;

        /// @brief Reads the hidden slots as the last edit left them.
        const HiddenSlots& hidden() const noexcept;

        /// @brief Takes over the hidden slots and the resting stages a loaded rig already holds, so
        /// the next edit keeps them and their settings.
        void adopt(const RigShape& shape, const RigController& rig);

    private:
        /// @brief Names a cabinet on its way from one room to another.
        struct CabinetMove
        {
                std::size_t from = 0;          ///< Holds the room it leaves.
                std::size_t to = 0;            ///< Holds the room it enters.
                std::optional<SlotId> cabinet; ///< Holds the cabinet, when the lane has one.
        };

        /// @brief Names what one transaction does beyond following the topology.
        struct Request
        {
                Change change;                                ///< Holds the change of the topology.
                std::optional<std::size_t> add_microphone_to; ///< Holds a room to add one to.
                std::optional<SlotId> remove_microphone;      ///< Holds a microphone to remove.
                std::optional<CabinetMove> move;              ///< Holds a cabinet to move.
                RoomMemory memory;        ///< Holds what the new rooms and placements are like.
                bool set_balance = false; ///< True to set every cabinet strip's balance afresh.
        };

        /// @brief Runs one transaction.
        void run(RigTopology& topology, RigController& rig, Request& request);

        /// @brief Fills a stage that opened with copies of the first path's gear.
        static void copy_first_path(RigTopology& topology, const StageAddress& opened,
                                    RigTransaction& edit);

        /// @brief Keeps a closed stage in place of what was kept of it before.
        void put_to_rest(RestingStage stage);

        /// @brief Hands over what is kept of a stage, or nullopt for nothing.
        std::optional<RestingStage> take_from_rest(const StageAddress& address);

        /// @brief Carries a moved cabinet's microphones over, then closes the rooms no cabinet
        /// stands in and renumbers what the request knows of the others.
        void place_rooms(RigTopology& topology, const RigController& rig, Request& request);

        /// @brief Creates or removes every hidden slot so that the topology's are the ones built.
        void place_hidden(const RigTopology& topology, RigTransaction& edit,
                          const Request& request);

        /// @brief Creates or removes one room's microphones, buses and strips.
        void place_microphones(std::size_t room, RigTransaction& edit, const Request& request);

        /// @brief Removes every rig slot that neither the topology nor this object holds.
        void remove_strays(const RigTopology& topology, RigTransaction& edit);

        /// @brief Replaces every edge and input of the rig, and moves each bus's mute and solo
        /// flags to the input its feeder now holds.
        void connect(const RigTopology& topology, RigTransaction& edit);

        /// @brief Makes a hidden slot live under a descriptor, creating it when it is not.
        /// @return True when the slot was created.
        bool ensure_slot(std::optional<SlotId>& slot, const char* descriptor_id,
                         RigTransaction& edit);

        /// @brief Removes a hidden slot when it is live, and forgets it.
        static void release_slot(std::optional<SlotId>& slot, RigTransaction& edit);

        HiddenSlots state_;
        std::vector<RestingStage> resting_;
};
