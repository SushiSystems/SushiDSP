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

#include <cstdint>
#include <optional>

namespace ui
{
    /// @brief Names what a key or a button of the recorder asks for.
    enum class Command : std::uint8_t
    {
        Play,      ///< Start or stop the tape.
        Record,    ///< Start or end a take.
        Rewind,    ///< Go back to the beginning.
        Loop,      ///< Repeat the selected clips, or the marked stretch.
        NewProject, ///< Start an empty project.
        Open,      ///< Open a project.
        Save,      ///< Save the project.
        SaveAs,    ///< Save the project to another file.
        Import,    ///< Put an audio file on the selected track.
        Export,    ///< Export the mix.
        Undo,      ///< Undo the last edit.
        Redo,      ///< Do the undone edit again.
        Split,     ///< Cut at the playhead.
        Duplicate, ///< Repeat the selected clips after them.
        Copy,      ///< Copy the selected clips.
        Paste,     ///< Put the copied clips at the playhead.
        Remove,    ///< Take the selected clips off.
        ZoomIn,    ///< Show less of the song, larger.
        ZoomOut,   ///< Show more of the song, smaller.
        ShowAll    ///< Show the whole song.
    };

    /// @brief Reports whether a command works on every page, and not on the tracks page alone.
    bool works_everywhere(Command command) noexcept;

    /// @brief Reads the command whose key went down this frame. While a text is typed or a
    /// question is open there is none.
    std::optional<Command> pressed_command();
} // namespace ui
