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
 * @brief Declares the cabinets of a rig's slots: their recipes, their files and their sound.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/io/ir.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_compiler.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_source.hpp>
#include <SushiDSP/session/gear_package/package_file.hpp>

#include "audio_files.hpp"
#include "response_library.hpp"
#include "slot_store.hpp"

/// @brief Turns the recipes of a rig's cabinets into the responses their nodes play: a file is read
/// once for as long as a slot uses it, and a computed response is compiled. Control thread only.
class SlotCabinets
{
    public:
        using SlotId = SlotStore::SlotId;

        /// @brief Binds the cabinets to the rate they are played at.
        /// @param files Reads the impulse responses and writes the exported ones; it outlives the
        /// cabinets.
        SlotCabinets(double sample_rate, SushiDSP::host::AudioFiles& files);

        /// @brief Names the folder a missing file is looked for in, by what it holds.
        void set_library(const std::string& folder);

        /// @brief Gives a slot a recipe at a person's request.
        /// @param node The slot's live node; nullptr keeps the recipe for the node built next.
        /// @param reason_out Receives why the recipe was refused; "" otherwise.
        /// @return True when the node took the sound, or the recipe was kept.
        bool install(SlotId id, SlotStore::Slot& slot, SushiDSP::CabinetDesign design,
                     SushiDSP::AudioNode* node, std::string& reason_out);

        /// @brief Gives a freshly built node the sound of its slot's recipe. The recipe stays
        /// whatever can be read of it.
        void restore(SlotId id, SlotStore::Slot& slot, SushiDSP::AudioNode& node);

        /// @brief Reads a file as a response at rest, whether or not it was read before.
        /// @return The response, or nothing with the reason.
        std::optional<SushiDSP::CabinetResponse> read(const std::string& path,
                                                      std::string& reason_out);

        /// @brief Lists the responses of a recipe whose file is not there.
        std::vector<std::size_t> missing(SushiDSP::CabinetDesign design);

        /// @brief Lists the speakers of a recipe whose file is not there; each plays its model.
        std::vector<std::size_t> missing_speakers(SushiDSP::CabinetDesign design);

        /// @brief Computes what a recipe sounds like.
        SushiDSP::Ir render(SushiDSP::CabinetDesign design);

        /// @brief Returns a recipe with its responses in step with the first one.
        SushiDSP::CabinetDesign align(SushiDSP::CabinetDesign design);

        /// @brief Writes what a recipe sounds like into a WAV file.
        /// @return True when it was written; otherwise the reason says why not.
        bool write(SushiDSP::CabinetDesign design, const std::string& path,
                   std::string& reason_out);

        /// @brief Gathers a recipe with the sounds it names, to hand on in one file.
        /// @param reason_out Receives which sound is missing.
        std::optional<SushiDSP::PackagedCabinet> pack(SushiDSP::CabinetDesign design,
                                                      std::string& reason_out);

        /// @brief Writes the sounds of a package the library lacks into it.
        /// @param reason_out Receives why a sound could not be written.
        /// @return The recipe with its files in place, or nothing.
        std::optional<SushiDSP::CabinetDesign> unpack(const SushiDSP::PackagedCabinet& cabinet,
                                                      std::string& reason_out);

        /// @brief Frees the responses a node has retired, when it hosts a cabinet.
        static void reclaim(SushiDSP::AudioNode& node);

        /// @brief Forgets one slot.
        void forget(SlotId slot);

        /// @brief Forgets every slot, and which files were missing.
        void clear();

    private:
        using Source = std::shared_ptr<const SushiDSP::CabinetSource>;

        /// @brief Reads or compiles the sound of every response, and writes into the recipe where
        /// each file was found and what it holds.
        /// @return One entry per response, null for a file that is not there, and after them one
        /// per speaker, null for one that plays its model.
        std::vector<Source> open(SushiDSP::CabinetDesign& design);

        /// @brief Writes one channel into a WAV file.
        /// @return True when it was written; otherwise the reason says why not.
        bool write_wav(const std::string& path, const std::vector<float>& samples,
                       double sample_rate, std::string& reason_out);

        /// @brief Reads the sounds of the speakers that play a file.
        /// @return One entry per speaker, null for one that plays its model.
        std::vector<Source> open_speakers(SushiDSP::CabinetDesign& design);

        /// @brief Reads the sound of one file, or takes the one a slot still uses.
        /// @param file The file's place; receives where it was found.
        /// @param hash The hash of its sound; receives what it holds.
        Source open(std::string& file, std::string& hash);

        /// @brief Copies the sound of a file into a package and shortens the file to its name.
        /// @return True when the file was there.
        bool pack(std::string& file, std::string& hash, SushiDSP::PackagedCabinet& cabinet);

        /// @brief Puts a package's sound into the library unless it is there already.
        /// @param name Names the file it is written to.
        /// @param file Receives where the sound is.
        /// @return True when the sound is in the library; otherwise the reason says why not.
        bool unpack(const std::string& name, const std::string& hash,
                    const SushiDSP::PackagedCabinet& cabinet, std::string& file,
                    std::string& reason_out);

        double sample_rate_;
        SushiDSP::host::AudioFiles& files_;
        ResponseLibrary library_;
        SushiDSP::CabinetCompiler compiler_;
        std::map<std::string, std::weak_ptr<const SushiDSP::CabinetSource>> read_;
        std::map<SlotId, std::vector<Source>> used_;

        /// @brief Holds the files that were looked for in vain, so a knob does not search again.
        std::set<std::string> absent_;
};
