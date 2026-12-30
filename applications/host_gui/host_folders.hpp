/**************************************************************************/
/* host_folders.hpp                                                       */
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
 * @file host_folders.hpp
 * @brief Declares where the host finds its own files.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

/// @brief Holds the folders and files that stand beside the executable.
struct HostFolders
{
        std::string responses; ///< Holds the folder of the cabinets' impulse responses.
        std::string cabinet;   ///< Holds the impulse response a new cabinet starts with.
        std::string hrtf;      ///< Holds the measured ears every room listens with.
        std::string fonts;     ///< Holds the folder of the GUI's fonts.
        std::string presets;   ///< Holds the folder of the rig presets.
        std::string addons;    ///< Holds the folder of the gear people made.
        std::string rooms;     ///< Holds the folder of the rooms people saved.
        std::string imports;   ///< Holds the folder compressed audio is decoded to.
        std::string takes;     ///< Holds the folder takes are recorded into at first.
        std::string projects;  ///< Holds the folder the lists of projects start in.
        std::string frozen;    ///< Holds the folder frozen tracks are rendered into.
        std::string recovery;  ///< Holds the file unsaved work is kept in.
        std::string settings;  ///< Holds the file of what the host remembers.
};

/// @brief Names the folders beside a running executable.
/// @param argv0 The process's argv[0]; without a path in it the working directory is meant.
HostFolders host_folders(const char* argv0);
