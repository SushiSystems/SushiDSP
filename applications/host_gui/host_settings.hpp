/**************************************************************************/
/* host_settings.hpp                                                      */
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
 * @file host_settings.hpp
 * @brief Declares what the host remembers between two runs, and the file it is kept in.
 * @author Mustafa Garip & Sushi Systems
 * @see applications/host_gui/README.md
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "audio_devices.hpp"

/// @brief Holds the version of the settings file this build writes.
inline constexpr int K_HOST_SETTINGS_VERSION = 2;

/// @brief Holds what the host remembers between two runs.
struct HostSettings
{
        std::optional<DeviceChoice> device; ///< Holds the last device that opened.
        std::string look;                   ///< Holds the look's name; empty for the first one.
        double extra_latency_ms = 0.0;      ///< Holds the delay the device does not report.
        std::uint32_t count_in_bars = 0;    ///< Holds the bars clicked before a take.
};

/// @brief Writes the settings as the text of the settings file.
std::string host_settings_to_json(const HostSettings& settings);

/// @brief Reads what host_settings_to_json() wrote, or an older version did. A key that is missing
/// keeps its default.
/// @throws std::runtime_error for text that is no settings file or one of a newer version.
HostSettings host_settings_from_json(const std::string& json_text);
