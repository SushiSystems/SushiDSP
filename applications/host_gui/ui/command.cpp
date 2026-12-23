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

#include <imgui.h>

namespace ui
{
    namespace
    {
        /// @brief Holds one key and what it asks for.
        struct KeyBinding
        {
                ImGuiKeyChord key; ///< Holds the key with what is held beside it.
                Command command;   ///< Holds what it asks for.
        };

        /// @brief Lists the keys.
        constexpr KeyBinding K_KEYS[] = {
            {ImGuiKey_Space, Command::Play},
            {ImGuiKey_R, Command::Record},
            {ImGuiKey_Home, Command::Rewind},
            {ImGuiKey_L, Command::Loop},
            {ImGuiMod_Ctrl | ImGuiKey_S, Command::Save},
            {ImGuiMod_Ctrl | ImGuiKey_Z, Command::Undo},
            {ImGuiMod_Ctrl | ImGuiKey_Y, Command::Redo},
            {ImGuiKey_S, Command::Split},
            {ImGuiMod_Ctrl | ImGuiKey_D, Command::Duplicate},
            {ImGuiMod_Ctrl | ImGuiKey_C, Command::Copy},
            {ImGuiMod_Ctrl | ImGuiKey_V, Command::Paste},
            {ImGuiKey_Delete, Command::Remove},
        };
    } // namespace

    bool works_everywhere(Command command) noexcept
    {
        return command == Command::Play || command == Command::Record ||
               command == Command::Rewind || command == Command::Save;
    }

    std::optional<Command> pressed_command()
    {
        if (ImGui::GetIO().WantTextInput ||
            ImGui::IsPopupOpen(nullptr,
                               ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel))
        {
            return std::nullopt;
        }
        for (const KeyBinding& binding : K_KEYS)
        {
            if (ImGui::IsKeyChordPressed(binding.key))
            {
                return binding.command;
            }
        }
        return std::nullopt;
    }
} // namespace ui
