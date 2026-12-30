/**************************************************************************/
/* tracks_menus.cpp                                                       */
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
 * @file tracks_menus.cpp
 * @brief Implements the menus of the tracks page.
 * @author Mustafa Garip
 */

#include "ui/tracks_menus.hpp"

#include <array>
#include <cstddef>

#include <imgui.h>

#include "ui/strip_controls.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds everything one menu is.
        struct MenuRow
        {
                TracksMenu menu;      ///< Names the menu.
                const char* title;    ///< Holds its title.
                float title_width;    ///< Holds the title's width on the bar.
                bool is_led_by_color; ///< True when the track's colors stand over its entries.
                CommandGroups groups; ///< Holds what it lists.
        };

        /// @brief Returns the row of a menu; the rows stand in the enum's order.
        const MenuRow& row_of(TracksMenu menu)
        {
            static const std::array<MenuRow, K_TRACKS_MENU_COUNT> K_MENUS = {{
                {TracksMenu::File,
                 "File",
                 54.0f,
                 false,
                 {{Command::NewProject, Command::Open},
                  {Command::Save, Command::SaveAs},
                  {Command::Import, Command::Export}}},
                {TracksMenu::Edit,
                 "Edit",
                 54.0f,
                 false,
                 {{Command::Undo, Command::Redo},
                  {Command::Cut, Command::Copy, Command::Paste, Command::Duplicate,
                   Command::Remove},
                  {Command::SelectAll},
                  {Command::Split, Command::ClipSettings}}},
                {TracksMenu::View,
                 "View",
                 54.0f,
                 false,
                 {{Command::ZoomIn, Command::ZoomOut, Command::ShowAll},
                  {Command::Follow, Command::Master},
                  {Command::TrackSettings, Command::ClipSettings}}},
                {TracksMenu::Track,
                 "Track",
                 54.0f,
                 true,
                 {{Command::TrackSettings, Command::OpenRig, Command::RigSwitch, Command::Freeze},
                  {Command::RecordHere, Command::Mute, Command::Solo},
                  {Command::ShowTakes, Command::Import},
                  {Command::AddTrack, Command::RemoveTrack}}},
                {TracksMenu::Transport,
                 "Transport",
                 86.0f,
                 false,
                 {{Command::Play, Command::Record, Command::Rewind, Command::Capture},
                  {Command::Loop, Command::Punch, Command::ClearSpan}}},
                {TracksMenu::Options,
                 "Options",
                 70.0f,
                 false,
                 {{Command::Snap, Command::Triplets},
                  {Command::Metronome}}},
                {TracksMenu::Clip,
                 "Clip",
                 54.0f,
                 false,
                 {{Command::ClipSettings},
                  {Command::Split, Command::Duplicate, Command::Loop},
                  {Command::Cut, Command::Copy, Command::Remove}}},
                {TracksMenu::Lane,
                 "Lane",
                 54.0f,
                 false,
                 {{Command::Paste, Command::Import, Command::SelectAll},
                  {Command::RecordHere, Command::ShowTakes, Command::OpenRig, Command::TrackSettings},
                  {Command::AddTrack, Command::RemoveTrack}}},
            }};
            return K_MENUS[static_cast<std::size_t>(menu)];
        }
    } // namespace

    const char* title_of(TracksMenu menu) noexcept
    {
        return row_of(menu).title;
    }

    float title_width_of(TracksMenu menu) noexcept
    {
        return row_of(menu).title_width;
    }

    const CommandGroups& commands_of(TracksMenu menu)
    {
        return row_of(menu).groups;
    }

    std::optional<Command> draw_menu_items(TracksMenu menu, const TracksDesks& desks,
                                           const TracksState& state)
    {
        std::optional<Command> asked;
        if (row_of(menu).is_led_by_color)
        {
            draw_color_swatches(desks.lanes, desks.tracks.selected());
            ImGui::Separator();
        }
        const CommandGroups& groups = commands_of(menu);
        for (const std::vector<Command>& group : groups)
        {
            if (&group != &groups.front())
            {
                ImGui::Separator();
            }
            for (const Command command : group)
            {
                const CommandState now = state_of(command, desks, state);
                if (ImGui::MenuItem(name_of(command), key_of(command), now.is_on,
                                    now.is_available))
                {
                    asked = command;
                }
            }
        }
        return asked;
    }
} // namespace ui
