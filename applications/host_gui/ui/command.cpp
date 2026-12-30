/**************************************************************************/
/* command.cpp                                                            */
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
 * @file command.cpp
 * @brief Implements the keys of the recorder.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/command.hpp"

#include <cstddef>
#include <iterator>

#include <imgui.h>

#include "ui/enum_table.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds everything one command is called and reached by.
        struct CommandRow
        {
                Command command;                   ///< Names the command.
                const char* name;                  ///< Holds what a menu calls it.
                ImGuiKeyChord key = ImGuiKey_None; ///< Holds its key with what is held beside it.
                const char* key_name = "";         ///< Holds how a menu writes the key.
                bool works_everywhere = false;     ///< True when its key works on every page.
        };

        /// @brief Lists the commands in the enum's order.
        constexpr CommandRow K_COMMANDS[] = {
            {Command::Play, "Play or stop", ImGuiKey_Space, "Space", true},
            {Command::Record, "Record", ImGuiKey_R, "R", true},
            {Command::Rewind, "Back to the beginning", ImGuiKey_Home, "Home", true},
            {Command::Capture, "Keep what you just played"},
            {Command::Loop, "Loop", ImGuiKey_L, "L"},
            {Command::Punch, "Record only inside the stretch"},
            {Command::ClearSpan, "Clear the stretch"},
            {Command::Metronome, "Metronome"},
            {Command::NewProject, "New", ImGuiMod_Ctrl | ImGuiKey_N, "Ctrl+N"},
            {Command::Open, "Open...", ImGuiMod_Ctrl | ImGuiKey_O, "Ctrl+O"},
            {Command::Save, "Save", ImGuiMod_Ctrl | ImGuiKey_S, "Ctrl+S", true},
            {Command::SaveAs, "Save as...",
             ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S, "Ctrl+Shift+S"},
            {Command::Import, "Put an audio file on the track..."},
            {Command::Export, "Export the mix..."},
            {Command::Undo, "Undo", ImGuiMod_Ctrl | ImGuiKey_Z, "Ctrl+Z"},
            {Command::Redo, "Redo", ImGuiMod_Ctrl | ImGuiKey_Y, "Ctrl+Y"},
            {Command::Split, "Split at the playhead", ImGuiKey_S, "S"},
            {Command::Duplicate, "Duplicate", ImGuiMod_Ctrl | ImGuiKey_D, "Ctrl+D"},
            {Command::Cut, "Cut", ImGuiMod_Ctrl | ImGuiKey_X, "Ctrl+X"},
            {Command::Copy, "Copy", ImGuiMod_Ctrl | ImGuiKey_C, "Ctrl+C"},
            {Command::Paste, "Paste", ImGuiMod_Ctrl | ImGuiKey_V, "Ctrl+V"},
            {Command::Remove, "Delete", ImGuiKey_Delete, "Delete"},
            {Command::SelectAll, "Select every clip", ImGuiMod_Ctrl | ImGuiKey_A, "Ctrl+A"},
            {Command::ClipSettings, "Clip settings..."},
            {Command::ZoomIn, "Zoom in"},
            {Command::ZoomOut, "Zoom out"},
            {Command::ShowAll, "Show the whole song"},
            {Command::Follow, "Follow the playhead"},
            {Command::Master, "Master strip"},
            {Command::Snap, "Snap to the grid"},
            {Command::Triplets, "Triplet grid"},
            {Command::AddTrack, "Add a track", ImGuiMod_Ctrl | ImGuiKey_T, "Ctrl+T"},
            {Command::TrackSettings, "Track settings..."},
            {Command::OpenRig, "Open the rig"},
            {Command::RecordHere, "Record onto this track"},
            {Command::Mute, "Mute"},
            {Command::Solo, "Solo"},
            {Command::RigSwitch, "Rig on"},
            {Command::Freeze, "Freeze"},
            {Command::ShowTakes, "Show the takes"},
            {Command::RemoveTrack, "Remove the track"},
        };

        static_assert(is_in_enum_order(K_COMMANDS, &CommandRow::command) &&
                          std::size(K_COMMANDS) == K_COMMAND_COUNT,
                      "every command has one row, in the enum's order");

        /// @brief Returns the row of a command.
        const CommandRow& row_of(Command command) noexcept
        {
            return K_COMMANDS[static_cast<std::size_t>(command)];
        }
    } // namespace

    const char* name_of(Command command) noexcept
    {
        return row_of(command).name;
    }

    const char* key_of(Command command) noexcept
    {
        return row_of(command).key_name;
    }

    std::string with_key(const std::string& text, Command command)
    {
        const std::string key = key_of(command);
        return key.empty() ? text : text + " (" + key + ")";
    }

    bool works_everywhere(Command command) noexcept
    {
        return row_of(command).works_everywhere;
    }

    std::optional<Command> pressed_command()
    {
        if (ImGui::GetIO().WantTextInput ||
            ImGui::IsPopupOpen(nullptr,
                               ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
        {
            return std::nullopt;
        }
        for (const CommandRow& row : K_COMMANDS)
        {
            if (row.key != ImGuiKey_None && ImGui::IsKeyChordPressed(row.key))
            {
                return row.command;
            }
        }
        return std::nullopt;
    }
} // namespace ui
