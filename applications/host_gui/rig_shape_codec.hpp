/**************************************************************************/
/* rig_shape_codec.hpp                                                    */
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
 * @file rig_shape_codec.hpp
 * @brief Declares the functions that write a rig's shape as JSON and read it back.
 * @author Mustafa Garip & Sushi Systems
 * @see applications/host_gui/README.md
 */

#pragma once

#include <functional>

#include <nlohmann/json_fwd.hpp>

#include "gear_kind.hpp"
#include "preset_format.hpp"
#include "rig_shape.hpp"
#include "ui/geometry.hpp"

/// @brief Writes a rig's shape as the "shape" object of a format 4 preset, every slot as its node
/// id. A slot the preset does not hold is left out.
nlohmann::json rig_shape_to_json(const RigShape& shape, const PresetIdBySlot& ids);

/// @brief Reads the "shape" object of a format 2 to 4 preset. A node id the preset does not hold is
/// left out; a slot that finds no place in a stage, and the gear of a stage no word names, are
/// dropped with a warning.
/// @param format The preset's format.
/// @param slots The slot of each node id.
/// @param kind_of Names what a slot's gear is; read for format 2, which names no stage.
RigShape rig_shape_from_json(const nlohmann::json& json, int format, const SlotByPresetId& slots,
                             const std::function<GearKind(ui::SlotId)>& kind_of);
