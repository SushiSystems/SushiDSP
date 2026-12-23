/**************************************************************************/
/* tracks_desks.hpp                                                       */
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
 * @file tracks_desks.hpp
 * @brief Declares what the tracks page works on.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "arrangement_desk.hpp"
#include "clip_lanes.hpp"
#include "freeze_desk.hpp"
#include "master_desk.hpp"
#include "project_desk.hpp"
#include "take_desk.hpp"
#include "tape_deck.hpp"
#include "track_list.hpp"
#include "ui/notice.hpp"
#include "ui/page.hpp"
#include "ui/project_files.hpp"
#include "ui/tape_controls.hpp"

namespace ui
{
    /// @brief Holds what the tracks page shows and changes outside itself.
    struct TracksDesks
    {
            TrackList& tracks;      ///< Holds the tracks and their strips.
            ClipLanes& lanes;       ///< Holds the lanes' names and takes files.
            ArrangementDesk& clips; ///< Holds what the lanes play.
            TapeDeck& tape;         ///< Holds the time and the tempo.
            TakeDesk& takes;        ///< Records.
            MasterDesk& master;     ///< Holds the master strip.
            FreezeDesk& freezer;    ///< Freezes tracks.
            ProjectDesk& project;   ///< Holds the project's file.
            ProjectFiles& files;    ///< Asks for the project's files.
            TapeControls& controls; ///< Carries out the transport's buttons.
            Notice& notice;         ///< Takes what came of an action.
            Page& page;             ///< Holds the page on show.
    };
} // namespace ui
