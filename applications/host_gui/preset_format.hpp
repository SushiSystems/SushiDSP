/**************************************************************************/
/* preset_format.hpp                                                      */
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
 * @file preset_format.hpp
 * @brief Declares the preset format this build writes and the maps between slots and node ids.
 * @author Mustafa Garip & Sushi Systems
 * @see applications/host_gui/README.md
 */

#pragma once

#include <unordered_map>

#include <SushiDSP/foundation/core/parameter_change.hpp>

#include "ui/geometry.hpp"

/// @brief Holds the preset format this build writes. Format 1 carried a room as a slot of the
/// chain; format 2 carried two stages and one room beside the edges and their ports; format 3
/// carries every stage and every room; format 4 also marks the slots that are switched off; format
/// 5 carries a cabinet's whole recipe where the others name one file; format 6 also says how a
/// computed cabinet is built, and the measures of a box that is no shipped one.
inline constexpr int K_PRESET_FORMAT = 6;

/// @brief Maps each slot to the id its node carries in the preset being written.
using PresetIdBySlot = std::unordered_map<ui::SlotId, SushiDSP::NodeHandle>;

/// @brief Maps each node id of the preset being read to the slot built for it.
using SlotByPresetId = std::unordered_map<int, ui::SlotId>;
