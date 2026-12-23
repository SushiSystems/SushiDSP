/**************************************************************************/
/* session_caretaker.hpp                                                  */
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
 * @file session_caretaker.hpp
 * @brief Declares what looks after the session on show.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "freeze_desk.hpp"
#include "host_folders.hpp"
#include "project_desk.hpp"
#include "project_keeper.hpp"
#include "rig_presets.hpp"
#include "session.hpp"
#include "session_bounce.hpp"
#include "session_presets.hpp"
#include "session_project.hpp"
#include "text_files.hpp"
#include "track_freezer.hpp"

/// @brief Looks after the session on show: sets a new one up, hands out what works on it, and
/// follows its takes, its frozen tracks and the copy of its unsaved work. Control thread only.
class SessionCaretaker
{
    public:
        /// @brief Reads what an earlier run left unsaved.
        /// @param folders Names the measured ears, the folders of takes and frozen tracks and the
        /// file of unsaved work.
        /// @param files Holds the projects and the presets; it outlives the object.
        SessionCaretaker(const HostFolders& folders, SushiDSP::host::TextFiles& files);

        /// @brief Gives a session its ears, its take folder and its count-in, and works on it from
        /// now on.
        /// @param session The session; it stays alive until let_go().
        void take_over(Session& session, std::uint32_t count_in_bars);

        /// @brief Lets go of the session, before another device takes it apart; without one it does
        /// nothing.
        void let_go();

        /// @brief Returns the project the session is.
        /// @pre A session was taken over and not let go.
        ProjectDesk& project();

        /// @brief Returns the presets of the selected track.
        /// @pre A session was taken over and not let go.
        RigPresets& presets();

        /// @brief Returns what freezes the tracks.
        /// @pre A session was taken over and not let go.
        FreezeDesk& freezer();

        /// @brief Takes the session as it stands for a new project with nothing unsaved.
        /// @pre A session was taken over and not let go.
        void begin_project();

        /// @brief Follows the take on record, the frozen tracks and the copy of unsaved work. Call
        /// once per GUI frame.
        /// @param now The time, in seconds.
        /// @return What went wrong, or "".
        /// @pre A session was taken over and not let go.
        std::string poll(double now);

        /// @brief Deletes the copy of unsaved work, as the program ends in order.
        void close();

    private:
        HostFolders folders_;
        SushiDSP::host::TextFiles& files_;
        SessionBounce bounce_;
        ProjectKeeper keeper_;
        Session* session_ = nullptr;
        std::optional<SessionProject> project_;
        std::optional<SessionPresets> presets_;
        std::optional<TrackFreezer> freezer_;

        /// @brief Remembers whether the session let go had nothing unsaved.
        bool was_saved_ = false;
};
