/**************************************************************************/
/* network_path.hpp                                                       */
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
 * @file network_path.hpp
 * @brief Declares which other computer a path leads to.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

/// @brief Stands for the computer of a path that leaves this one and does not say plainly where to.
inline constexpr const char* K_NO_COMPUTER = "/";

/// @brief Returns the computer a network path names, in lower case, or "" for a path of this one.
/// @return K_NO_COMPUTER for a device path that is no share, for one that climbs with "..", and for
/// one that names nothing.
std::string computer_of(const std::string& path);
