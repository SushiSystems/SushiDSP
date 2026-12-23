/**************************************************************************/
/* preset_library.cpp                                                     */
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
 * @file preset_library.cpp
 * @brief Implements the folder of rig presets.
 * @author Mustafa Garip & Sushi Systems
 */

#include "preset_library.hpp"

#include <algorithm>
#include <filesystem>
#include <system_error>
#include <utility>

namespace
{
    /// @brief Holds the extension a preset is written with.
    constexpr const char* K_EXTENSION = ".json";
} // namespace

PresetLibrary::PresetLibrary(std::string folder, const ui::DirectorySource& source)
    : folder_(std::move(folder)), source_(source)
{
    refresh();
}

void PresetLibrary::refresh()
{
    const std::size_t extension = std::string(K_EXTENSION).size();
    names_.clear();
    for (const ui::DirectoryEntry& entry :
         ui::list_directory(folder_, std::vector<std::string>{K_EXTENSION}, source_))
    {
        if (!entry.is_directory)
        {
            names_.push_back(entry.name.substr(0, entry.name.size() - extension));
        }
    }
}

const std::string& PresetLibrary::folder() const noexcept
{
    return folder_;
}

const std::vector<std::string>& PresetLibrary::names() const noexcept
{
    return names_;
}

std::string PresetLibrary::path_of(const std::string& name) const
{
    return folder_ + "/" + name + K_EXTENSION;
}

bool PresetLibrary::make_folder(std::string& error_out) const
{
    std::error_code problem;
    std::filesystem::create_directories(folder_, problem);
    if (problem)
    {
        error_out = "the folder '" + folder_ + "' cannot be created: " + problem.message();
        return false;
    }
    return true;
}

std::optional<std::string> PresetLibrary::neighbour(const std::string& name, int step) const
{
    if (names_.empty())
    {
        return std::nullopt;
    }
    const auto found = std::find(names_.begin(), names_.end(), name);
    if (found == names_.end())
    {
        return step < 0 ? names_.back() : names_.front();
    }
    const int count = static_cast<int>(names_.size());
    const int index = static_cast<int>(found - names_.begin());
    return names_[static_cast<std::size_t>((index + step + count) % count)];
}

std::string PresetLibrary::refusal_of(const std::string& name)
{
    if (name.empty())
    {
        return "Type a name for the preset.";
    }
    if (name.find_first_of("\\/:*?\"<>|") != std::string::npos)
    {
        return "A preset's name cannot hold \\ / : * ? \" < > or |.";
    }
    return "";
}
