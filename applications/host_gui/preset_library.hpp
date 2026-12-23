/**************************************************************************/
/* preset_library.hpp                                                     */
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
 * @file preset_library.hpp
 * @brief Declares the folder of rig presets and the preset that is on show.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "ui/directory_listing.hpp"

/// @brief Lists the rig presets of one folder by name.
class PresetLibrary
{
    public:
        /// @brief Binds the library to a folder and reads it.
        /// @param folder The folder; one that does not exist reads as empty.
        /// @param source Reads the folder; it outlives the library.
        PresetLibrary(std::string folder, const ui::DirectorySource& source);

        /// @brief Reads the folder again.
        void refresh();

        /// @brief Reads the folder's path.
        const std::string& folder() const noexcept;

        /// @brief Reads the presets' names, in alphabetical order, without the extension.
        const std::vector<std::string>& names() const noexcept;

        /// @brief Returns the file a preset's name stands for.
        std::string path_of(const std::string& name) const;

        /// @brief Creates the folder when it is not there yet.
        /// @param error_out Receives the reason when it cannot be created.
        /// @return False when the folder cannot be created.
        bool make_folder(std::string& error_out) const;

        /// @brief Names the preset a number of steps from another, wrapping at both ends.
        /// @param name The preset on show; one the folder does not hold counts as none.
        /// @param step -1 or 1.
        /// @return The name, or nullopt when the folder holds no preset.
        std::optional<std::string> neighbour(const std::string& name, int step) const;

        /// @brief Reports why a text cannot name a preset, or "" when it can.
        static std::string refusal_of(const std::string& name);

    private:
        std::string folder_;
        const ui::DirectorySource& source_;
        std::vector<std::string> names_;
};
