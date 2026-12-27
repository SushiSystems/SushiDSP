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

#include <string>

#include <nlohmann/json.hpp>

#include <SushiDSP/session/gear_package/cabinet_codec.hpp>
#include <SushiDSP/session/gear_package/gear_codec.hpp>

void write_slot(const SlotSnapshot& slot, nlohmann::json& object)
{
    object["type"] = slot.descriptor_id;
    nlohmann::json params = nlohmann::json::object();
    for (const auto& [param_id, value] : slot.parameters)
    {
        params[param_id] = value;
    }
    object["params"] = params;
    if (!(slot.gear == SushiDSP::GearDesign()))
    {
        object["gear"] = SushiDSP::gear_to_json(slot.gear);
    }
    if (!(slot.cabinet == SushiDSP::CabinetDesign()))
    {
        object["cabinet"] = SushiDSP::cabinet_to_json(slot.cabinet);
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
    if (object.contains("gear"))
    {
        slot.gear = SushiDSP::gear_from_json(object.at("gear"));
    }
    if (object.contains("cabinet"))
    {
        slot.cabinet = SushiDSP::cabinet_from_json(object.at("cabinet"));
    }
    else if (const std::string file = object.value("cabinet_ir", std::string()); !file.empty())
    {
        slot.cabinet = SushiDSP::cabinet_of(file);
    }
    slot.bypassed = object.value("bypassed", false);
    slot.switched_off = object.value("switched_off", false);
    return slot;
}
