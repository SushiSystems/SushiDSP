/**************************************************************************/
/* master_codec.cpp                                                       */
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
 * @file master_codec.cpp
 * @brief Implements the reading and the writing of the master strip.
 * @author Mustafa Garip
 */

#include "master_codec.hpp"

#include <algorithm>
#include <cstddef>

#include <nlohmann/json.hpp>

#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/nodes/fet_limiter/fet_limiter.hpp>
#include <SushiDSP/nodes/program_eq/program_eq.hpp>

namespace
{
    /// @brief Writes a rack unit of the master: its switch and its controls by their ids.
    nlohmann::json unit_to_json(const MasterUnit& unit, const SushiDSP::NodeDescriptor& descriptor)
    {
        nlohmann::json values = nlohmann::json::object();
        for (std::size_t index = 0; index < descriptor.parameter_count; ++index)
        {
            values[descriptor.parameters[index].id] = unit.values[index];
        }
        return {{"on", unit.is_on}, {"values", values}};
    }

    /// @brief Reads a rack unit unit_to_json() wrote; a missing key keeps what is there, and a
    /// control past its range is held to it.
    void read_unit(const nlohmann::json& object, const SushiDSP::NodeDescriptor& descriptor,
                   MasterUnit& unit)
    {
        unit.is_on = object.value("on", unit.is_on);
        const nlohmann::json values = object.value("values", nlohmann::json::object());
        for (std::size_t index = 0; index < descriptor.parameter_count; ++index)
        {
            const SushiDSP::ParameterDescriptor& parameter = descriptor.parameters[index];
            unit.values[index] = std::clamp(values.value(parameter.id, unit.values[index]),
                                            parameter.min, parameter.max);
        }
    }
} // namespace

nlohmann::json master_to_json(const MasterSettings& master)
{
    return {{"equalizer", unit_to_json(master.equalizer, SushiDSP::program_eq_descriptor())},
            {"limiter", unit_to_json(master.limiter, SushiDSP::fet_limiter_descriptor())},
            {"level_db", master.level_db},
            {"ceiling_on", master.ceiling_on},
            {"ceiling_db", master.ceiling_db}};
}

MasterSettings master_from_json(const nlohmann::json& object)
{
    MasterSettings master = default_master_settings();
    const nlohmann::json nothing = nlohmann::json::object();
    read_unit(object.value("equalizer", nothing), SushiDSP::program_eq_descriptor(),
              master.equalizer);
    read_unit(object.value("limiter", nothing), SushiDSP::fet_limiter_descriptor(),
              master.limiter);
    master.level_db = object.value("level_db", master.level_db);
    master.ceiling_on = object.value("ceiling_on", master.ceiling_on);
    master.ceiling_db = object.value("ceiling_db", master.ceiling_db);
    return master;
}
