/**************************************************************************/
/* session_file.hpp                                                       */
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
 *  @file session_file.hpp
 *  @brief Declares the session's documents: the project, and one track's rig preset.
 *  @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <string>

#include "session.hpp"
#include "text_files.hpp"

/// @brief Holds the extension a project file is written with.
inline constexpr const char* K_PROJECT_FILE_EXTENSION = ".sdproject";

/// @brief Writes the whole session as one document, which is what a project file holds: the first
/// track's rig as a preset writes it, the timeline, and every track's strip, preset path and rig
/// under `"track_rigs"`.
/// @throws std::runtime_error when a rig does not serialize.
std::string session_to_json(const Session& session);

/// @brief Replaces the session from a document session_to_json() wrote, or from a preset of one
/// rig, whose lanes then become tracks that pass their audio by an empty rig.
/// @throws std::runtime_error when the document is malformed or a rig in it is refused; the session
/// is then as it was.
void session_from_json(Session& session, const std::string& json_text);

/// @brief Empties the session into a new project: one track, no clip, an empty rig and a
/// default strip. The tempo and the loop are left as they are.
void new_project(Session& session);

/// @brief Loads a rig preset file into a track's rig and remembers the path. The track's lane is
/// left as it is.
/// @param files Reads the preset file; the filesystem by default.
/// @return False, with the reason, when the file cannot be read or the rig refuses it.
bool load_track_rig(Session& session, std::size_t index, const std::string& path,
                    std::string& error_out,
                    const SushiDSP::host::TextFiles& files = SushiDSP::host::disk_text_files());

/// @brief Writes a track's rig to a preset file and remembers the path.
/// @param files Writes the preset file; the filesystem by default.
/// @return False, with the reason, when the rig does not serialize or the file cannot be written.
bool save_track_rig(Session& session, std::size_t index, const std::string& path,
                    std::string& error_out,
                    SushiDSP::host::TextFiles& files = SushiDSP::host::disk_text_files());

/// @brief Reads a whole text file through a port and logs the refusal.
/// @param files The port; the filesystem by default.
/// @return False, with the reason, when the file cannot be opened.
bool read_text_file(const std::string& path, std::string& text_out, std::string& error_out,
                    const SushiDSP::host::TextFiles& files = SushiDSP::host::disk_text_files());

/// @brief Writes a whole text file through a port, replacing what is there, and logs the refusal.
/// @param files The port; the filesystem by default.
/// @return False, with the reason, when the file cannot be opened for writing.
bool write_text_file(const std::string& path, const std::string& text, std::string& error_out,
                     SushiDSP::host::TextFiles& files = SushiDSP::host::disk_text_files());
