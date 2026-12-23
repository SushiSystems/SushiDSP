/**************************************************************************/
/* rig_presets.hpp                                                        */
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
 * @file rig_presets.hpp
 * @brief Declares the interface that loads and saves the rig on show as a preset file.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

/// @brief Loads and saves the rig on show as a preset file. GUI thread only.
class RigPresets
{
    public:
        virtual ~RigPresets() = default;

        /// @brief Reads the file the rig was loaded from or saved to, or "" for none.
        virtual std::string path() const = 0;

        /// @brief Replaces the rig from a preset file.
        /// @param error_out Receives why it was refused.
        /// @return True when the rig is the preset's.
        virtual bool load(const std::string& path, std::string& error_out) = 0;

        /// @brief Writes the rig to a preset file.
        /// @param error_out Receives why it was not written.
        /// @return True when the file holds the rig.
        virtual bool save(const std::string& path, std::string& error_out) = 0;
};
