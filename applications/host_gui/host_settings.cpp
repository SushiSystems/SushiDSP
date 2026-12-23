/**************************************************************************/
/* host_settings.cpp                                                      */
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
 * @file host_settings.cpp
 * @brief Implements the settings file.
 * @author Mustafa Garip & Sushi Systems
 */

#include "host_settings.hpp"

#include <array>
#include <stdexcept>

#include <nlohmann/json.hpp>

namespace
{
    using SushiDSP::ChannelSelection;

    /// @brief Names one selection of channels in the file.
    struct ChannelWord
    {
            ChannelSelection selection; ///< Holds the selection.
            const char* word;           ///< Holds its name.
    };

    /// @brief Lists the selections the file names.
    constexpr std::array<ChannelWord, 3> K_CHANNEL_WORDS = {{{ChannelSelection::Left, "left"},
                                                             {ChannelSelection::Right, "right"},
                                                             {ChannelSelection::Stereo, "stereo"}}};

    /// @brief Returns the word of a selection.
    std::string word_of(ChannelSelection selection)
    {
        for (const ChannelWord& entry : K_CHANNEL_WORDS)
        {
            if (entry.selection == selection)
            {
                return entry.word;
            }
        }
        return K_CHANNEL_WORDS.front().word;
    }

    /// @brief Reads a selection from an object, or keeps the one given for a word it does not know.
    ChannelSelection selection_in(const nlohmann::json& object, const char* key,
                                  ChannelSelection otherwise)
    {
        const std::string word = object.value(key, std::string());
        for (const ChannelWord& entry : K_CHANNEL_WORDS)
        {
            if (word == entry.word)
            {
                return entry.selection;
            }
        }
        return otherwise;
    }

    /// @brief Turns a file of version 1, which knew nothing of recording, into one of version 2.
    void add_recording_settings(nlohmann::json& object)
    {
        const HostSettings defaults;
        object["extra_latency_ms"] = defaults.extra_latency_ms;
        object["count_in_bars"] = defaults.count_in_bars;
    }
} // namespace

std::string host_settings_to_json(const HostSettings& settings)
{
    nlohmann::json object = {{"format_version", K_HOST_SETTINGS_VERSION},
                             {"look", settings.look},
                             {"extra_latency_ms", settings.extra_latency_ms},
                             {"count_in_bars", settings.count_in_bars}};
    if (settings.device.has_value())
    {
        object["device"] = {{"driver", settings.device->driver},
                            {"input", word_of(settings.device->input)},
                            {"output", word_of(settings.device->output)}};
    }
    return object.dump(4);
}

HostSettings host_settings_from_json(const std::string& json_text)
{
    try
    {
        nlohmann::json object = nlohmann::json::parse(json_text);
        const int version = object.at("format_version").get<int>();
        if (version < 1 || version > K_HOST_SETTINGS_VERSION)
        {
            throw std::runtime_error("the settings file is version " + std::to_string(version) +
                                     " and this build reads version " +
                                     std::to_string(K_HOST_SETTINGS_VERSION));
        }
        if (version < 2)
        {
            add_recording_settings(object);
        }
        HostSettings settings;
        settings.look = object.value("look", std::string());
        settings.extra_latency_ms = object.value("extra_latency_ms", settings.extra_latency_ms);
        settings.count_in_bars = object.value("count_in_bars", settings.count_in_bars);
        if (object.contains("device"))
        {
            const nlohmann::json& device = object.at("device");
            DeviceChoice choice;
            choice.driver = device.value("driver", std::string());
            choice.input = selection_in(device, "input", choice.input);
            choice.output = selection_in(device, "output", choice.output);
            settings.device = choice;
        }
        return settings;
    }
    catch (const nlohmann::json::exception& problem)
    {
        throw std::runtime_error(std::string("the settings file cannot be read: ") +
                                 problem.what());
    }
}
