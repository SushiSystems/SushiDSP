/**************************************************************************/
/* host_folders.cpp                                                       */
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
 * @file host_folders.cpp
 * @brief Implements where the host finds its own files.
 * @author Mustafa Garip & Sushi Systems
 */

#include "host_folders.hpp"

#include <cstddef>

HostFolders host_folders(const char* argv0)
{
    const std::string path = argv0 != nullptr ? argv0 : "";
    const std::size_t cut = path.find_last_of("/\\");
    const std::string root = cut == std::string::npos ? "" : path.substr(0, cut + 1);
    HostFolders folders;
    folders.responses = root + "assets/ir";
    folders.cabinet = folders.responses + "/default_4x12.wav";
    folders.hrtf = root + "assets/hrtf/sadie2_ku100_48k.hrtf";
    folders.fonts = root + "assets/fonts";
    folders.presets = root + "presets";
    folders.addons = root + "addons";
    folders.rooms = root + "rooms";
    folders.imports = root + "cache/imported_audio";
    folders.takes = root + "takes";
    folders.projects = root + "projects";
    folders.frozen = root + "cache/frozen_tracks";
    folders.recovery = root + "recovery.sdproject";
    folders.settings = root + "settings.json";
    return folders;
}
