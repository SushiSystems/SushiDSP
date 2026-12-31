/**************************************************************************/
/* open_rig.hpp                                                           */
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
 * @file open_rig.hpp
 * @brief Declares the rig that is open for edits, with its chain and its last refusal.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <string>

#include "rig_controller.hpp"
#include "rig_topology.hpp"
#include "topology_applier.hpp"

/// @brief Holds the rig on show, its chain and why the last edit of either was refused. The
/// editors of the chain, the rooms and the mixer share one. Every call but the constructor and
/// the readers needs a rig open()ed before it. GUI thread only.
class OpenRig final
{
    public:
        using SlotId = RigController::SlotId;

        /// @brief Takes a rig over: its recorded shape, or its slots as one path when it has none.
        /// @param rig The rig every later edit goes to; it outlives them.
        /// @return A line to show the person, or "" when there is nothing to say.
        std::string open(RigController& rig);

        /// @brief Returns the rig that is open.
        RigController& rig() const noexcept;

        /// @brief Reads the chain.
        const RigTopology& topology() const noexcept;

        /// @brief Reads the hidden slots: the mixer's and the rooms'.
        const HiddenSlots& hidden() const noexcept;

        /// @brief Reads why the last edit was refused, or "" when it was not.
        const std::string& error() const noexcept;

        /// @brief Records a refusal that no edit threw, or "" to forget the last one.
        void set_error(std::string reason) noexcept;

        /// @brief Runs an edit and records its refusal.
        /// @param edit Throws a std::exception to refuse.
        /// @return True when the edit went through.
        bool attempt(const std::function<void()>& edit);

        /// @brief Changes the chain, as one transaction. Throws as TopologyApplier::edit() does,
        /// and so do the edits below as theirs; each belongs inside an attempt().
        void edit(const TopologyApplier::Change& change);

        /// @brief Switches the chain type.
        void switch_chain_type(ChainType type);

        /// @brief Puts the cabinet of a lane in another room.
        void move_cabinet(std::size_t lane, std::size_t room);

        /// @brief Adds a microphone to a room and returns its slot.
        SlotId add_microphone(std::size_t room);

        /// @brief Removes a microphone and its strip.
        void remove_microphone(SlotId microphone);

        /// @brief Wires the rig anew after its chain as it stands.
        void rewire();

    private:
        RigController* rig_ = nullptr;
        RigTopology topology_;
        TopologyApplier applier_;
        std::string error_;
};
