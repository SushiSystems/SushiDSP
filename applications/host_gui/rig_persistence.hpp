/**************************************************************************/
/* rig_persistence.hpp                                                    */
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

/** @file rig_persistence.hpp
 *  @brief Declares the preset codec that writes and reads a rig graph and a session timeline.
 *  @author Mustafa Garip
 */

#pragma once

#include <string>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/session/rig_preset/node_catalogue.hpp>

#include "slot_graph.hpp"

/// @brief Writes a preset from a SlotGraph with preset_writer.hpp and reads one back into it with
/// preset_reader.hpp. The graph does not know it exists. GUI thread only.
class RigPersistence
{
    public:
        /// @brief Binds the codec to the graph it serializes.
        /// @param info The prepare info a loaded preset's scratch graph is built at.
        /// @param graph The rig graph to write from and rebuild into.
        /// @param catalogue Resolves each node's type string; it outlives the codec. The default is
        /// the node registry.
        RigPersistence(const SushiDSP::PrepareInfo& info, SlotGraph& graph,
                       const SushiDSP::NodeCatalogue& catalogue =
                           SushiDSP::registry_node_catalogue());

        /// @brief Serializes the current rig to JSON via SushiDSP::serialize_rig_to_json(), as
        /// format 4. Cabinet IR is included via the `"cabinet_ir"` JSON field and a room's
        /// arrangement via `"room"`. Every slot is written; a bypassed one carries
        /// `"bypassed": true` and one that is off `"switched_off": true`. Beside `"nodes"` sit
        /// `"format"`, the `"edges"` with their ports, the rig's `"shape"` when one was recorded, and
        /// a non-empty ir_folder() as `"ir_folder"`.
        /// @throws std::runtime_error if the unbypassed graph does not compile, which is what the
        /// preset records; a caller writing to a file must serialize before it truncates the file.
        std::string save_to_json() const;

        /// @brief Replaces the entire rig from JSON and republishes. Fresh SlotIds are assigned in the
        /// preset's node order. A format 1 preset loads with its room taken out of the chain and kept
        /// for take_legacy_room().
        /// @throws std::runtime_error if json_text is malformed, if its format is newer than this build
        /// reads, or if a room it carries is refused.
        /// @see applications/host_gui/README.md, "Preset format"
        void load_from_json(const std::string& json_text);

    private:
        SushiDSP::PrepareInfo info_;
        SlotGraph& graph_;
        const SushiDSP::NodeCatalogue& catalogue_;
};
