/**************************************************************************/
/* room_shelf.cpp                                                         */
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
 * @file room_shelf.cpp
 * @brief Implements the folder of the rooms a person saved.
 * @author Mustafa Garip
 */

#include "room_shelf.hpp"

#include <algorithm>
#include <cctype>
#include <exception>
#include <stdexcept>
#include <utility>

#include <nlohmann/json.hpp>

#include <SushiDSP/foundation/log/log.hpp>

#include "file_name.hpp"
#include "host_gui_log_category.hpp"
#include "room_codec.hpp"

namespace
{
    /// @brief Holds the extension a room is written with.
    constexpr const char* K_EXTENSION = ".sdroom";

    /// @brief Returns a text in lower case, as a file system that ignores case compares it.
    std::string lowered(std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(),
                       [](unsigned char letter)
                       {
                           return static_cast<char>(std::tolower(letter));
                       });
        return text;
    }

    /// @brief Reads a room from the text of its file.
    /// @throws std::exception for a text that is no room, or one of another version.
    SavedRoom room_from_text(const std::string& path, const std::string& text)
    {
        const nlohmann::json document = nlohmann::json::parse(text);
        const int version = document.at("format_version").get<int>();
        if (version != K_ROOM_FILE_VERSION)
        {
            throw std::runtime_error("the room is of version " + std::to_string(version) +
                                     " and this program reads version " +
                                     std::to_string(K_ROOM_FILE_VERSION));
        }
        SavedRoom room{path, document.at("name").get<std::string>(),
                       SushiDSP::Room::Arrangement::from_scene(
                           room_scene_from_json(document.at("room")))};
        std::string reason;
        if (!room.arrangement.is_valid(reason))
        {
            throw std::runtime_error(reason);
        }
        return room;
    }
} // namespace

const SavedRoom* saved_room_of(const std::vector<SavedRoom>& rooms,
                               const SushiDSP::room::RoomScene& shell)
{
    for (const SavedRoom& room : rooms)
    {
        SushiDSP::room::RoomScene saved = room.arrangement.shell();
        saved.cabinet = shell.cabinet;
        if (SushiDSP::Room::shells_equal(saved, shell))
        {
            return &room;
        }
    }
    return nullptr;
}

RoomShelf::RoomShelf(std::string folder, SushiDSP::host::TextFiles& files,
                     const ui::DirectorySource& source)
    : folder_(std::move(folder)), files_(files), source_(source)
{
    refresh();
}

void RoomShelf::refresh()
{
    rooms_.clear();
    for (const ui::DirectoryEntry& entry :
         ui::list_directory(folder_, std::vector<std::string>{K_EXTENSION}, source_))
    {
        if (entry.is_directory)
        {
            continue;
        }
        const std::string path = path_in(folder_, entry.name);
        std::string text;
        std::string reason;
        try
        {
            if (!files_.read(path, text, reason))
            {
                throw std::runtime_error(reason);
            }
            rooms_.push_back(room_from_text(path, text));
        }
        catch (const std::exception& problem)
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY, "the saved room {} is left out: {}", path,
                        problem.what());
        }
    }
    std::stable_sort(rooms_.begin(), rooms_.end(),
                     [](const SavedRoom& left, const SavedRoom& right)
                     {
                         return left.name < right.name;
                     });
}

const std::vector<SavedRoom>& RoomShelf::rooms() const noexcept
{
    return rooms_;
}

std::string RoomShelf::path_of(const std::string& name) const
{
    return path_in(folder_, safe_file_name(name) + K_EXTENSION);
}

bool RoomShelf::replaces(const std::string& name) const
{
    const std::string path = lowered(path_of(name));
    return std::any_of(rooms_.begin(), rooms_.end(),
                       [&path](const SavedRoom& room)
                       {
                           return lowered(room.path) == path;
                       });
}

bool RoomShelf::put(const std::string& name, const SushiDSP::Room::Arrangement& room,
                    std::string& reason_out)
{
    reason_out.clear();
    if (name.find_first_not_of(' ') == std::string::npos)
    {
        reason_out = "Give it a name first.";
        return false;
    }
    const nlohmann::json document = {{"format_version", K_ROOM_FILE_VERSION},
                                     {"name", name},
                                     {"room", room_scene_to_json(scene_of(room))}};
    if (!files_.write(path_of(name), document.dump(2), reason_out))
    {
        return false;
    }
    refresh();
    return true;
}

std::string RoomShelf::remove(const std::string& path)
{
    const std::string reason = files_.remove(path);
    refresh();
    return reason;
}
