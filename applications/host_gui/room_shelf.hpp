/**************************************************************************/
/* room_shelf.hpp                                                         */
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
 * @file room_shelf.hpp
 * @brief Declares the folder of the rooms a person saved.
 * @author Mustafa Garip
 * @see applications/host_gui/README.md, "Saved rooms"
 */

#pragma once

#include <string>
#include <vector>

#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>

#include "text_files.hpp"
#include "ui/directory_listing.hpp"

/// @brief Holds the version of the room files this build writes.
inline constexpr int K_ROOM_FILE_VERSION = 1;

/// @brief Holds one saved room.
struct SavedRoom
{
        std::string path; ///< Holds the file.
        std::string name; ///< Holds what it is called.

        /// @brief Holds the room with a cabinet and the listener where they stood.
        SushiDSP::Room::Arrangement arrangement;
};

/// @brief Finds the saved room a shell equals, whatever stands in it and wherever.
/// @return The room, or nullptr when none does.
const SavedRoom* saved_room_of(const std::vector<SavedRoom>& rooms,
                               const SushiDSP::room::RoomScene& shell);

/// @brief Keeps rooms as files of one folder and lists them by name. Control thread only.
class RoomShelf
{
    public:
        /// @param folder The folder; one that does not exist reads as empty.
        /// @param files Reads and writes the rooms.
        /// @param source Reads the folder; it and the files outlive the shelf.
        RoomShelf(std::string folder, SushiDSP::host::TextFiles& files,
                  const ui::DirectorySource& source);

        /// @brief Reads the folder again. A file that is no room is left out and logged.
        void refresh();

        /// @brief Lists the rooms in the order of their names.
        const std::vector<SavedRoom>& rooms() const noexcept;

        /// @brief Reports whether a room saved under a name would take the place of another.
        bool replaces(const std::string& name) const;

        /// @brief Saves a room with its furniture; its microphones are not kept.
        /// @param reason_out Receives why it was not saved.
        /// @return True when it stands in the folder.
        bool put(const std::string& name, const SushiDSP::Room::Arrangement& room,
                 std::string& reason_out);

        /// @brief Deletes a saved room.
        /// @return Why it is still there, or "".
        std::string remove(const std::string& path);

    private:
        /// @brief Returns the file a name stands for.
        std::string path_of(const std::string& name) const;

        std::string folder_;
        SushiDSP::host::TextFiles& files_;
        const ui::DirectorySource& source_;
        std::vector<SavedRoom> rooms_;
};
