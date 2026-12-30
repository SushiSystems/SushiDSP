/**************************************************************************/
/* project_bar.hpp                                                        */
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
 * @file project_bar.hpp
 * @brief Declares the bar over the lanes with the project and the edits.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <optional>

#include "ui/canvas.hpp"
#include "ui/command.hpp"
#include "ui/tracks_commands.hpp"
#include "ui/tracks_desks.hpp"

namespace ui
{
    /// @brief Holds the bar's height, in design units.
    inline constexpr float K_PROJECT_BAR_HEIGHT = 44.0f;

    /// @brief Draws the menus from File to Options, the project's name, and the buttons of what is
    /// used most: undo, the cut, the snap and the zoom. While an export runs its progress stands
    /// beside the name.
    /// @return The command a menu or a button asked for this frame.
    std::optional<Command> draw_project_bar(const Canvas& canvas, float width,
                                            const TracksDesks& desks, const TracksState& state);
} // namespace ui
