/**************************************************************************/
/* file_browser.hpp                                                       */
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
 * @file file_browser.hpp
 * @brief Declares the directory browser that reports the file the user picked.
 * @author Mustafa Garip
 */

#pragma once

#include <optional>
#include <string>
#include <vector>

namespace ui
{
    /// @brief Names what a dragged take carries: its path, with its terminator.
    inline constexpr const char* K_TAKE_PAYLOAD = "TAKE_FILE_PATH";

    /// @brief Draws a directory listing the user can walk, and reports the file they picked.
    /// @param id The ImGui id, unique within the window.
    /// @param directory In/out: the directory on show, "" for the list of the drives. The browser
    /// rewrites it when the user opens a subdirectory or goes up, so the caller can remember it.
    /// @param extension The extension to offer, e.g. ".wav".
    /// @return The picked file's full path, or std::nullopt on every frame the user picks
    /// nothing.
    std::optional<std::string> FileBrowser(const char* id, std::string& directory,
                                           const std::string& extension);

    /// @brief Draws a directory listing offering several extensions at once, so the takes
    /// browser can show songs beside recordings.
    /// @param id The ImGui id, unique within the window.
    /// @param directory In/out: the directory on show, rewritten as the user walks it.
    /// @param extensions The extensions to offer, e.g. { ".wav", ".mp3" }.
    /// @return The picked file's full path, or std::nullopt on every frame the user picks
    /// nothing.
    std::optional<std::string> FileBrowser(const char* id, std::string& directory,
                                           const std::vector<std::string>& extensions);

    /// @brief Reports whether a file may be dragged onto an arrangement lane.
    /// @param path The file's path; its extension is read case-insensitively.
    /// @return True for a kind of file audio_formats.hpp lists.
    bool is_take_file(const std::string& path);
} // namespace ui
