/**************************************************************************/
/* file_name.hpp                                                          */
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
 * @file file_name.hpp
 * @brief Declares how a file is named on the screen.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

/// @brief Returns the last part of a path, with its extension.
std::string file_name_of(const std::string& path);

/// @brief Returns the last part of a path without its extension.
std::string file_stem_of(const std::string& path);

/// @brief Returns a text as a file name every system takes: what one refuses becomes '-', and a
/// name longer than 80 bytes is cut between two letters.
std::string safe_file_name(const std::string& text);

/// @brief Reports whether a path ends with an extension, whatever its case.
/// @param extension The extension with its dot, e.g. ".wav".
bool has_extension(const std::string& path, const std::string& extension);

/// @brief Joins a folder and a file name; without a folder the name alone is returned.
std::string path_in(const std::string& folder, const std::string& name);
