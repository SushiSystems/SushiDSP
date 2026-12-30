/**************************************************************************/
/* command.hpp                                                            */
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
 * @file command.hpp
 * @brief Declares what the keys and the buttons of the recorder ask for.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace ui
{
    /// @brief Names what a key, a button or a menu of the recorder asks for. The commands of a
    /// track work on the selected one.
    enum class Command : std::uint8_t
    {
        Play,          ///< Start or stop the tape.
        Record,        ///< Start or end a take.
        Rewind,        ///< Go back to the beginning.
        Capture,       ///< Keep what was played while nothing was recording.
        Loop,          ///< Repeat the selected clips, or the marked stretch.
        Punch,         ///< Record only inside the marked stretch, or anywhere.
        ClearSpan,     ///< Unmark the stretch.
        Metronome,     ///< Switch the click.
        NewProject,    ///< Start an empty project.
        Open,          ///< Open a project.
        Save,          ///< Save the project.
        SaveAs,        ///< Save the project to another file.
        Import,        ///< Put an audio file on the track.
        Export,        ///< Export the mix.
        Undo,          ///< Undo the last edit.
        Redo,          ///< Do the undone edit again.
        Split,         ///< Cut at the playhead.
        Duplicate,     ///< Repeat the selected clips after them.
        Cut,           ///< Copy the selected clips and take them off.
        Copy,          ///< Copy the selected clips.
        Paste,         ///< Put the copied clips at the playhead.
        Remove,        ///< Take the selected clips off.
        SelectAll,     ///< Select every clip.
        ClipSettings,  ///< Show the level and the fades of the selected clips, or hide them.
        ZoomIn,        ///< Show less of the song, larger.
        ZoomOut,       ///< Show more of the song, smaller.
        ShowAll,       ///< Show the whole song.
        Follow,        ///< Keep the playhead in view, or let it go.
        Master,        ///< Show the master strip, or hide it.
        Snap,          ///< Lay clips against the grid, or let them go free.
        Triplets,      ///< Divide the beats of the grid in three, or in two.
        AddTrack,      ///< Add a track with an empty rig.
        TrackSettings, ///< Show the whole strip of the track, or hide it.
        OpenRig,       ///< Go to the gear of the track.
        RecordHere,    ///< Record onto the track, or onto whichever is selected.
        Mute,          ///< Mute the track, or let it be heard.
        Solo,          ///< Hear the track alone, or with the others.
        RigSwitch,     ///< Switch the rig on or off.
        Freeze,        ///< Render the rig into a file, or run it again.
        ShowTakes,     ///< Show the takes of the track, or hide them.
        RemoveTrack    ///< Remove the track.
    };

    /// @brief Counts the commands.
    inline constexpr std::size_t K_COMMAND_COUNT =
        static_cast<std::size_t>(Command::RemoveTrack) + 1;

    /// @brief Returns what a menu calls a command.
    const char* name_of(Command command) noexcept;

    /// @brief Returns the key of a command as a menu writes it, or "" when it has none.
    const char* key_of(Command command) noexcept;

    /// @brief Returns a text with the command's key after it in brackets, when it has one.
    std::string with_key(const std::string& text, Command command);

    /// @brief Reports whether a command works on every page, and not on the tracks page alone.
    bool works_everywhere(Command command) noexcept;

    /// @brief Reads the command whose key went down this frame. While a text is typed or a
    /// question is open there is none.
    std::optional<Command> pressed_command();
} // namespace ui
