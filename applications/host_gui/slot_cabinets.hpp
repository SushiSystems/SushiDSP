/**************************************************************************/
/* slot_cabinets.hpp                                                      */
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
 * @file slot_cabinets.hpp
 * @brief Declares the loader that puts impulse responses into the nodes that host a cabinet.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <set>
#include <string>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/io/ir.hpp>

#include "audio_files.hpp"
#include "slot_store.hpp"

/// @brief Reads impulse responses, installs them into cabinet nodes and remembers which slots host
/// one. Control thread only.
class SlotCabinets
{
    public:
        using SlotId = SlotStore::SlotId;

        /// @brief Binds the loader to the rate its responses are resampled to.
        /// @param files Reads the impulse responses; it outlives the loader.
        SlotCabinets(double sample_rate, SushiDSP::host::AudioFiles& files);

        /// @brief Records whether the node a slot was just built as hosts a cabinet.
        void node_built(SlotId slot, SushiDSP::AudioNode& node);

        /// @brief Reports whether the node a slot was last built as hosts a cabinet.
        bool hosts(SlotId slot) const;

        /// @brief Installs a response at a person's request and stores its path in the slot.
        /// @param node The slot's live node; nullptr stores the path for the node built next.
        /// @param reason_out Receives why the response was refused; "" otherwise.
        /// @return True when the node took the response, or the path was stored.
        /// @throws std::runtime_error if the file cannot be opened or parsed.
        bool install(SlotId id, SlotStore::Slot& slot, const std::string& path,
                     SushiDSP::AudioNode* node, std::string& reason_out) const;

        /// @brief Gives a freshly built node the response its slot names. A slot whose response
        /// cannot be had forgets the path.
        void restore(SlotId id, SlotStore::Slot& slot, SushiDSP::AudioNode& node) const;

        /// @brief Frees the responses a node has retired, when it hosts a cabinet.
        static void reclaim(SushiDSP::AudioNode& node);

        /// @brief Forgets one slot.
        void forget(SlotId slot);

        /// @brief Forgets every slot.
        void clear();

    private:
        /// @brief Reads a file, mixes it down to mono and conditions it at the loader's rate.
        /// @throws std::runtime_error when the file cannot be read.
        SushiDSP::Ir read(const std::string& path) const;

        double sample_rate_;
        SushiDSP::host::AudioFiles& files_;
        std::set<SlotId> hosts_;
};
