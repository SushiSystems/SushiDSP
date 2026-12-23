/**************************************************************************/
/* tracks_commands.hpp                                                    */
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
 * @file tracks_commands.hpp
 * @brief Declares how the recorder's commands are carried out.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "ui/command.hpp"
#include "ui/file_dialog.hpp"
#include "ui/lane_editor.hpp"
#include "ui/timeline_look.hpp"
#include "ui/tracks_desks.hpp"

namespace ui
{
    /// @brief Holds what the tracks page keeps between two frames.
    struct TracksState
    {
            LaneEditor editor;         ///< Holds the selected and the copied clips.
            TimelineLook look;         ///< Holds the zoom, the scroll and the grid.
            FileDialog import;         ///< Asks for an audio file to put on a track.
            float lanes_width = 900.0f; ///< Holds how wide the lanes were drawn last.
            bool has_master = true;    ///< Marks the master strip as shown.
    };

    /// @brief Carries a command out.
    void carry_out(Command command, const TracksDesks& desks, TracksState& state);
} // namespace ui
