/**************************************************************************/
/* package_shelf.hpp                                                      */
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
 * @file package_shelf.hpp
 * @brief Declares the folder a person's gear and cabinets stand in.
 * @author Mustafa Garip
 */

#pragma once

#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/session/gear_package/package_file.hpp>

#include "text_files.hpp"
#include "ui/directory_listing.hpp"

/// @brief Holds what a list shows of one package.
struct ShelvedPackage
{
        std::string path;   ///< Holds the file.
        std::string name;   ///< Holds what it is called.
        std::string author; ///< Holds who made it.
        std::string base;   ///< Holds the product it was made from; "" for a cabinet.
};

/// @brief Keeps packages as files of one folder, lists them by name, and reads the files packages
/// are made from. Control thread only.
class PackageShelf
{
    public:
        /// @param folder The folder; one that does not exist reads as empty.
        /// @param files Reads and writes the packages.
        /// @param source Reads the folder; it and the files outlive the shelf.
        PackageShelf(std::string folder, SushiDSP::host::TextFiles& files,
                     const ui::DirectorySource& source);

        /// @brief Reads the folder again. A file that is no package is left out.
        void refresh();

        /// @brief Lists the packages in the order of their names.
        const std::vector<ShelvedPackage>& packages() const noexcept;

        /// @brief Reads a package from anywhere.
        /// @param reason_out Receives why it cannot be used.
        std::optional<SushiDSP::GearPackage> open(const std::string& path,
                                                  std::string& reason_out) const;

        /// @brief Reads the compiled code of one socket from anywhere.
        /// @param reason_out Receives why the file is no code.
        std::optional<SushiDSP::GearProgramFile> read_code(const std::string& path,
                                                           std::string& reason_out) const;

        /// @brief Writes a package into the folder, over the one of the same name and author.
        /// @param reason_out Receives why it was not written.
        /// @return True when it stands on the shelf.
        bool put(const SushiDSP::GearPackage& package, std::string& reason_out);

        /// @brief Deletes a package of the shelf.
        /// @return Why it is still there, or "".
        std::string remove(const std::string& path);

        /// @brief Returns the folder's path.
        const std::string& folder() const noexcept;

    private:
        std::string folder_;
        SushiDSP::host::TextFiles& files_;
        const ui::DirectorySource& source_;
        std::vector<ShelvedPackage> packages_;
};
