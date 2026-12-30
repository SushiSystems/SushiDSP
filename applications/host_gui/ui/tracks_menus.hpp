/**************************************************************************/
/* tracks_menus.hpp                                                       */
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
 * @file tracks_menus.hpp
 * @brief Declares the menus of the tracks page and what each of them lists.
 * @author Mustafa Garip
 * @see command.hpp
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "ui/command.hpp"
#include "ui/tracks_commands.hpp"
#include "ui/tracks_desks.hpp"

namespace ui
{
    /// @brief Names a menu of the tracks page.
    enum class TracksMenu : std::uint8_t
    {
        File,      ///< The bar's first: projects, files in and out.
        Edit,      ///< The bar's second: what is done to clips.
        View,      ///< The bar's third: the zoom and what is on show.
        Track,     ///< The bar's fourth, and a header's: the selected track.
        Transport, ///< The bar's fifth: the tape.
        Options,   ///< The bar's last: how the grid and the click behave.
        Clip,      ///< A clip's: what is done to the selected clips.
        Lane       ///< An empty lane's: what is put there, and its track.
    };

    /// @brief Lists the menus of the bar from the left.
    inline constexpr TracksMenu K_BAR_MENUS[] = {TracksMenu::File,  TracksMenu::Edit,
                                                 TracksMenu::View,  TracksMenu::Track,
                                                 TracksMenu::Transport, TracksMenu::Options};

    /// @brief Counts the menus.
    inline constexpr std::size_t K_TRACKS_MENU_COUNT =
        static_cast<std::size_t>(TracksMenu::Lane) + 1;

    /// @brief Returns what the bar calls a menu.
    const char* title_of(TracksMenu menu) noexcept;

    /// @brief Returns the width of a menu's title on the bar.
    float title_width_of(TracksMenu menu) noexcept;

    /// @brief Holds the commands of a menu in groups with a line between two of them.
    using CommandGroups = std::vector<std::vector<Command>>;

    /// @brief Returns what a menu lists.
    const CommandGroups& commands_of(TracksMenu menu);

    /// @brief Draws a menu's entries into the open popup, each with its key and its tick. Those of
    /// a track are led by its colours.
    /// @return The command that was chosen this frame.
    std::optional<Command> draw_menu_items(TracksMenu menu, const TracksDesks& desks,
                                           const TracksState& state);
} // namespace ui
