/**************************************************************************/
/* selector_tile.hpp                                                      */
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
 * @file selector_tile.hpp
 * @brief Declares the frame and the name of an entry in the list of gear.
 * @author Mustafa Garip
 */

#pragma once

#include <string>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    /// @brief Holds the space a list keeps free for its scrollbar, inside the right margin.
    inline constexpr float K_LIST_SCROLL_SPACE = 10.0f;

    /// @brief Holds the gap between the two columns of a list.
    inline constexpr float K_TILE_GAP = 9.0f;

    /// @brief Draws the frame of an entry and reads what the pointer did to it.
    /// @param marked True for the entry the rig holds.
    Press draw_tile(const Canvas& canvas, const Rect& box, bool marked);

    /// @brief Writes an entry's name, centred under its picture.
    /// @param above How far over the entry's lower edge it stands.
    void draw_tile_name(const Canvas& canvas, const Rect& box, const std::string& name,
                        bool marked, float above = 18.0f);
} // namespace ui
