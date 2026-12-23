/**************************************************************************/
/* remembered_settings.cpp                                                */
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
 * @file remembered_settings.cpp
 * @brief Implements the settings of the last run.
 * @author Mustafa Garip & Sushi Systems
 */

#include "remembered_settings.hpp"

#include <exception>
#include <utility>

#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"

RememberedSettings::RememberedSettings(std::string path, SushiDSP::host::TextFiles& files)
    : path_(std::move(path)), files_(files)
{
    std::string text;
    std::string missing;
    if (!files_.read(path_, text, missing))
    {
        return;
    }
    try
    {
        settings_ = host_settings_from_json(text);
    }
    catch (const std::exception& problem)
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "reading '{}' failed: {}; the host starts with its defaults", path_,
                    problem.what());
    }
}

const HostSettings& RememberedSettings::settings() const noexcept
{
    return settings_;
}

void RememberedSettings::keep(const HostSettings& settings)
{
    const std::string text = host_settings_to_json(settings);
    if (text == host_settings_to_json(settings_))
    {
        return;
    }
    settings_ = settings;
    std::string problem;
    if (!files_.write(path_, text, problem))
    {
        SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                    "writing '{}' failed: {}; the next run starts with the older settings", path_,
                    problem);
    }
}
