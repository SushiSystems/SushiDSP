/**************************************************************************/
/* project_format.cpp                                                     */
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
 * @file project_format.cpp
 * @brief Implements how an older project document is read.
 * @author Mustafa Garip & Sushi Systems
 */

#include "project_format.hpp"

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>

namespace
{
    /// @brief Turns the loop of version 1, which was only written while it ran, into the stretch
    /// marked on the ruler.
    void to_version_2(nlohmann::json& document)
    {
        if (!document.contains("loop"))
        {
            return;
        }
        const nlohmann::json loop = document.at("loop");
        document.erase("loop");
        document["span"] = {{"begin_frame", loop.value("begin_frames", std::uint64_t{0})},
                            {"end_frame", loop.value("end_frames", std::uint64_t{0})},
                            {"looped", true},
                            {"punched", false}};
    }

    /// @brief Turns the power a track had in version 3 into its rig's switch: a track that was off
    /// was silent, so its rig is off and it is muted.
    void to_version_4(nlohmann::json& document)
    {
        if (!document.contains("track_rigs"))
        {
            return;
        }
        for (nlohmann::json& row : document.at("track_rigs"))
        {
            if (!row.contains("strip"))
            {
                continue;
            }
            nlohmann::json& strip = row.at("strip");
            if (strip.value("switched_off", false))
            {
                strip["rig_bypassed"] = true;
                strip["muted"] = true;
                strip["soloed"] = false;
            }
            strip.erase("switched_off");
        }
    }
} // namespace

nlohmann::json upgraded_project(nlohmann::json document)
{
    const int version = document.value("format_version", 1);
    if (version > K_PROJECT_FORMAT_VERSION)
    {
        throw std::runtime_error("the project is of version " + std::to_string(version) +
                                 " and this program reads up to version " +
                                 std::to_string(K_PROJECT_FORMAT_VERSION));
    }
    if (version < 2)
    {
        to_version_2(document);
    }
    // A version 2 document names nothing that is switched off and needs no step of its own.
    if (version < 4)
    {
        to_version_4(document);
    }
    document["format_version"] = K_PROJECT_FORMAT_VERSION;
    return document;
}
