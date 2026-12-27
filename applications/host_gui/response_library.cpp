/**************************************************************************/
/* response_library.cpp                                                   */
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
 * @file response_library.cpp
 * @brief Implements the reading of impulse responses and the search for one that moved.
 * @author Mustafa Garip
 */

#include "response_library.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <utility>
#include <vector>

#include "file_name.hpp"

ResponseLibrary::ResponseLibrary(const SushiDSP::host::AudioFiles& files) : files_(files)
{
}

void ResponseLibrary::set_folder(const std::string& folder)
{
    folder_ = folder;
}

SushiDSP::CabinetSource ResponseLibrary::read(const std::string& path, double sample_rate) const
{
    SushiDSP::PackagedSound mono = sound(path);
    return SushiDSP::make_cabinet_source(std::move(mono.samples), mono.sample_rate, sample_rate);
}

std::string ResponseLibrary::find(const SushiDSP::CabinetResponse& response) const
{
    const bool named = !response.file.empty() && files_.exists(response.file);
    if (named && (response.hash.empty() || holds(response.file, response.hash)))
    {
        return response.file;
    }
    if (!response.hash.empty() && !folder_.empty())
    {
        std::vector<std::string> candidates = files_.list(folder_);
        const std::string name = file_name_of(response.file);
        std::stable_partition(candidates.begin(), candidates.end(),
                              [&name](const std::string& path)
                              {
                                  return file_name_of(path) == name;
                              });
        const auto found = std::find_if(candidates.begin(), candidates.end(),
                                        [this, &response](const std::string& path)
                                        {
                                            return holds(path, response.hash);
                                        });
        if (found != candidates.end())
        {
            return *found;
        }
    }
    return named ? response.file : std::string();
}

std::string ResponseLibrary::place_for(const std::string& name, const std::string& hash) const
{
    return path_in(folder_, safe_file_name(name) + "-" + hash.substr(0, 8) + ".wav");
}

SushiDSP::PackagedSound ResponseLibrary::sound(const std::string& path) const
{
    const SushiDSP::Take take = files_.read(path);
    if (take.channels() == 0u)
    {
        throw std::runtime_error("impulse response '" + path + "' holds no channel");
    }
    std::vector<float> samples(take.frames(), 0.0f);
    for (std::uint32_t channel = 0; channel < take.channels(); ++channel)
    {
        const float* const from = take.channel(channel);
        for (std::size_t frame = 0; frame < samples.size(); ++frame)
        {
            samples[frame] += from[frame];
        }
    }
    for (float& sample : samples)
    {
        sample /= static_cast<float>(take.channels());
    }
    return {take.sample_rate(), std::move(samples)};
}

bool ResponseLibrary::holds(const std::string& path, const std::string& hash) const
{
    try
    {
        return SushiDSP::response_hash(sound(path).samples) == hash;
    }
    catch (const std::exception&)
    {
        // A file that does not parse is no response, whatever it is.
        return false;
    }
}
