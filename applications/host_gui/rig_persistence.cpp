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
#include "project_format.hpp"
#include "timeline_codec.hpp"

RigPersistence::RigPersistence(const SushiDSP::PrepareInfo& info, SlotGraph& graph,
                               SessionTimeline& session, const SushiDSP::NodeCatalogue& catalogue)
    : info_(info), graph_(graph), session_(session), catalogue_(catalogue)
{

}

std::string RigPersistence::save_to_json(PresetScope scope) const
{
    nlohmann::json document = rig_to_json(graph_, catalogue_);
    if (scope == PresetScope::Session)
    {
        document["format_version"] = K_PROJECT_FORMAT_VERSION;
        timeline_to_json(session_, document);
    }
    return document.dump(2);
}

void RigPersistence::load_from_json(const std::string& json_text, PresetScope scope)
{
    const nlohmann::json document = nlohmann::json::parse(json_text);
    const RigPlan rig = read_rig_plan(document, info_, catalogue_);
    if (scope == PresetScope::Session)
    {
        apply_timeline(timeline_from_json(upgraded_project(document)), info_.sample_rate,
                       session_);
    }
    apply_rig_plan(rig, graph_);
}
