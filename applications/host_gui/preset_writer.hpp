/**************************************************************************/
/* preset_writer.hpp                                                      */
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
 * @file preset_writer.hpp
 * @brief Declares the function that writes a rig graph as the rig half of a preset.
 * @author Mustafa Garip & Sushi Systems
 * @see applications/host_gui/README.md
 */

#pragma once

#include <nlohmann/json_fwd.hpp>

#include <SushiDSP/session/rig_preset/node_catalogue.hpp>

#include "slot_graph.hpp"

/// @brief Writes a rig as a preset document: "format", every slot under "nodes", the "edges" with
/// their ports, the "shape" when one was recorded and a non-empty "ir_folder". A bypassed slot
/// carries "bypassed", a cabinet its "cabinet_ir" and a room its "room".
/// @param catalogue Resolves each slot's product; a slot of an unlisted one keeps its values.
/// @throws std::runtime_error if the unbypassed graph, which is what a preset records, does not
/// compile.
nlohmann::json rig_to_json(const SlotGraph& graph, const SushiDSP::NodeCatalogue& catalogue);
