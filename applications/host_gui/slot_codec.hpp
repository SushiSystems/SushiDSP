/**************************************************************************/
/* slot_codec.hpp                                                         */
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
 * @file slot_codec.hpp
 * @brief Declares the functions that write one slot's settings as JSON and read them back.
 * @author Mustafa Garip & Sushi Systems
 * @see applications/host_gui/README.md
 */

#pragma once

#include <nlohmann/json_fwd.hpp>

#include "slot_snapshot.hpp"

/// @brief Writes a slot's settings into an object: "type", "params", and "gear", "cabinet",
/// "bypassed" and "switched_off" when they are set. The slot's room is written by room_codec.hpp.
void write_slot(const SlotSnapshot& slot, nlohmann::json& object);

/// @brief Reads what write_slot() wrote, and the one file a format before 5 names a cabinet by
/// under "cabinet_ir", with every numeric parameter the object holds, whether or not this build
/// lists the product.
/// @throws nlohmann::json::exception for an object without a "type".
SlotSnapshot slot_from_json(const nlohmann::json& object);
