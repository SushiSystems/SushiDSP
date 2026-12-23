/**************************************************************************/
/* master_codec.hpp                                                       */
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
 * @file master_codec.hpp
 * @brief Writes the master strip as the "master" object of a project and reads it back.
 * @author Mustafa Garip
 */

#pragma once

#include <nlohmann/json_fwd.hpp>

#include "master_desk.hpp"

/// @brief Writes the strip: each rack unit by the ids of its controls, the fader and the ceiling.
nlohmann::json master_to_json(const MasterSettings& master);

/// @brief Reads an object master_to_json() wrote. A missing key keeps the value of a strip at rest,
/// and a control past its range is held to it.
/// @throws nlohmann::json::exception when a value is of another type.
MasterSettings master_from_json(const nlohmann::json& object);
