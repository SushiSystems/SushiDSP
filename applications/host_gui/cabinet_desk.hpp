/**************************************************************************/
/* cabinet_desk.hpp                                                       */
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
 * @file cabinet_desk.hpp
 * @brief Declares the port through which a page reads and sets the rig's cabinets.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>
#include <SushiDSP/session/gear_package/package_file.hpp>

#include "cabinet_sound.hpp"
#include "ui/geometry.hpp"

/// @brief Reads and sets the recipes of a rig's cabinets. GUI thread only.
class CabinetDesk : public CabinetSound
{
    public:
        /// @brief Reads a cabinet's recipe; one without a response passes the raw sound.
        virtual SushiDSP::CabinetDesign cabinet_design(ui::SlotId cabinet) const = 0;

        /// @brief Gives a cabinet a recipe, heard at once. A response whose file is missing stays
        /// in the recipe and is left out of the sound.
        /// @param reason_out Receives why it was refused.
        /// @return True when the cabinet took it.
        virtual bool set_cabinet_design(ui::SlotId cabinet, const SushiDSP::CabinetDesign& design,
                                        std::string& reason_out) = 0;

        /// @brief Reads a file as a response at rest, named after the file.
        /// @param reason_out Receives why the file cannot be read.
        /// @return The response, or nothing.
        virtual std::optional<SushiDSP::CabinetResponse> read_response(const std::string& path,
                                                                       std::string& reason_out) = 0;

        /// @brief Lists the responses of a recipe whose file is not there, by their place in it.
        virtual std::vector<std::size_t>
        missing_responses(const SushiDSP::CabinetDesign& design) = 0;

        /// @brief Lists the speakers of a recipe whose file is not there, by their place on the
        /// baffle. Each plays its model.
        virtual std::vector<std::size_t>
        missing_speakers(const SushiDSP::CabinetDesign& design) = 0;

        /// @brief Returns a recipe with its responses in step with the first one.
        virtual SushiDSP::CabinetDesign align_design(const SushiDSP::CabinetDesign& design) = 0;

        /// @brief Writes what a recipe sounds like into a WAV file, for any program that takes one.
        /// @param reason_out Receives why the file could not be written.
        /// @return True when it was.
        virtual bool export_design(const SushiDSP::CabinetDesign& design, const std::string& path,
                                   std::string& reason_out) = 0;

        /// @brief Gathers a recipe with the sounds it names, to hand on in one file.
        /// @param reason_out Receives which sound is missing.
        virtual std::optional<SushiDSP::PackagedCabinet>
        pack_design(const SushiDSP::CabinetDesign& design, std::string& reason_out) = 0;

        /// @brief Puts the sounds of a package beside the shipped ones.
        /// @param reason_out Receives why a sound could not be written.
        /// @return The recipe with its files in place, or nothing.
        virtual std::optional<SushiDSP::CabinetDesign>
        unpack_design(const SushiDSP::PackagedCabinet& cabinet, std::string& reason_out) = 0;

        /// @brief Reads the folder the files were last chosen from, or "" for none.
        virtual std::string ir_folder() const = 0;

        /// @brief Remembers the folder the files are chosen from.
        virtual void set_ir_folder(const std::string& path) = 0;
};
