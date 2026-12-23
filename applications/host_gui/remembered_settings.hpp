/**************************************************************************/
/* remembered_settings.hpp                                                */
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
 * @file remembered_settings.hpp
 * @brief Declares the settings of the last run and the file they are kept in.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include "host_settings.hpp"
#include "text_files.hpp"

/// @brief Reads the settings file once and writes it when a setting changes.
class RememberedSettings
{
    public:
        /// @brief Reads the settings. A missing file, or one that cannot be read, leaves the
        /// defaults.
        /// @param files Holds the file; it outlives the object.
        RememberedSettings(std::string path, SushiDSP::host::TextFiles& files);

        /// @brief Reads the settings as they were last read or written.
        const HostSettings& settings() const noexcept;

        /// @brief Keeps the settings; the file is written only when they changed.
        void keep(const HostSettings& settings);

    private:
        std::string path_;
        SushiDSP::host::TextFiles& files_;
        HostSettings settings_;
};
