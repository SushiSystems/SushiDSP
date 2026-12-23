/**************************************************************************/
/* project_format.hpp                                                     */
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
 * @file project_format.hpp
 * @brief Declares the versions of the project document and how an older one is read.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <nlohmann/json_fwd.hpp>

/// @brief Holds the version of the project document this build writes. Version 3 names what is
/// switched off; a version 2 document names nothing and needs no change.
inline constexpr int K_PROJECT_FORMAT_VERSION = 3;

/// @brief Brings a project document of any earlier version to K_PROJECT_FORMAT_VERSION, one
/// version at a time. A document without "format_version" is of version 1.
/// @throws std::runtime_error for a document of a newer version, naming both.
/// @see applications/host_gui/README.md, "The project document"
nlohmann::json upgraded_project(nlohmann::json document);
