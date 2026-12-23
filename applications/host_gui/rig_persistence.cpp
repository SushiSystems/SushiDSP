/**************************************************************************/
/* rig_persistence.cpp                                                    */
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

/** @file rig_persistence.cpp
 *  @brief Implements the preset codec over the codecs of its two halves.
 *  @author Mustafa Garip
 */

#include "rig_persistence.hpp"

#include <nlohmann/json.hpp>

#include "preset_reader.hpp"
#include "preset_writer.hpp"

RigPersistence::RigPersistence(const SushiDSP::PrepareInfo& info, SlotGraph& graph,
                               const SushiDSP::NodeCatalogue& catalogue)
    : info_(info), graph_(graph), catalogue_(catalogue)
{

}

std::string RigPersistence::save_to_json() const
{
    return rig_to_json(graph_, catalogue_).dump(2);
}

void RigPersistence::load_from_json(const std::string& json_text)
{
    apply_rig_plan(read_rig_plan(nlohmann::json::parse(json_text), info_, catalogue_), graph_);
}
