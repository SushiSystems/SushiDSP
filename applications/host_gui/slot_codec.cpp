/**************************************************************************/
/* slot_codec.cpp                                                         */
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
 * @file slot_codec.cpp
 * @brief Implements the JSON form of one slot's settings.
 * @author Mustafa Garip & Sushi Systems
 */

#include "slot_codec.hpp"

#include <nlohmann/json.hpp>

void write_slot(const SlotSnapshot& slot, nlohmann::json& object)
{
    object["type"] = slot.descriptor_id;
    nlohmann::json params = nlohmann::json::object();
    for (const auto& [param_id, value] : slot.parameters)
    {
        params[param_id] = value;
    }
    object["params"] = params;
    if (!slot.cabinet_path.empty())
    {
        object["cabinet_ir"] = slot.cabinet_path;
    }
    if (slot.bypassed)
    {
        object["bypassed"] = true;
    }
    if (slot.switched_off)
    {
        object["switched_off"] = true;
    }
}

SlotSnapshot slot_from_json(const nlohmann::json& object)
{
    SlotSnapshot slot;
    slot.descriptor_id = object.at("type").get<std::string>();
    if (object.contains("params") && object.at("params").is_object())
    {
        for (const auto& [param_id, value] : object.at("params").items())
        {
            if (value.is_number())
            {
                slot.parameters[param_id] = value.get<float>();
            }
        }
    }
    slot.cabinet_path = object.value("cabinet_ir", std::string());
    slot.bypassed = object.value("bypassed", false);
    slot.switched_off = object.value("switched_off", false);
    return slot;
}
