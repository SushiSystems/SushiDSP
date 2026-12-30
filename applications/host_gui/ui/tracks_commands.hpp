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

#include <cstddef>
#include <cstdint>
#include <optional>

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
            LaneEditor editor;          ///< Holds the selected and the copied clips.
            TimelineLook look;          ///< Holds the zoom, the scroll and the grid.
            FileDialog import;          ///< Asks for an audio file to put on a track.
            float lanes_width = 900.0f; ///< Holds how wide the lanes were drawn last.
            bool has_master = true;     ///< Marks the master strip as shown.
            bool has_track_window = false; ///< Marks the selected track's window as open.
            bool has_clip_window = false;  ///< Marks the selected clips' window as open.

            /// @brief Holds the frame the file that is asked for goes to; nullopt for the playhead.
            std::optional<std::uint64_t> import_frame;

            /// @brief Holds the track whose files are asked about before it is removed.
            std::optional<std::size_t> removal;
    };

    /// @brief Holds how a command stands for whoever is about to ask for it.
    struct CommandState
    {
            bool is_available = true; ///< False when it would do nothing now.
            bool is_on = false;       ///< Marks a switch as on.
    };

    /// @brief Reads how a command stands.
    CommandState state_of(Command command, const TracksDesks& desks, const TracksState& state);

    /// @brief Carries a command out.
    /// @param at The frame clips and files are put at; nullopt for the playhead.
    void carry_out(Command command, const TracksDesks& desks, TracksState& state,
                   std::optional<std::uint64_t> at = std::nullopt);
} // namespace ui
