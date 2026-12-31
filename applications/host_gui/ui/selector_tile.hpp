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

#include <cstddef>
#include <set>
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

    /// @brief Holds the height a tile takes besides its picture.
    inline constexpr float K_TILE_FRAME = 46.0f;

    /// @brief Lays the entries of a list out in two columns, each a picture over a name.
    struct TileGrid
    {
            float width;  ///< Holds the width of both columns.
            Vec2 picture; ///< Holds the size of each picture.

            /// @brief Lays out pictures that are nearly as wide as their tiles.
            /// @param width The width of both columns.
            /// @param height The height of each picture.
            static TileGrid with_wide_pictures(float width, float height) noexcept;

            /// @brief Returns the frame of an entry, the grid's upper left corner at the origin.
            Rect tile(std::size_t place) const noexcept;

            /// @brief Returns where in a frame the picture is drawn.
            Rect picture_in(const Rect& tile) const noexcept;

            /// @brief Returns the height that many entries take, with the gap under the last row.
            float height(std::size_t count) const noexcept;
    };

    /// @brief Draws the headings of a list and remembers which of them are closed.
    class TileHeadings
    {
        public:
            /// @brief Holds how far under a heading's upper edge its entries start.
            static constexpr float K_STEP = 40.0f;

            /// @brief Draws a heading, which opens and closes its group.
            /// @param y The heading's upper edge.
            /// @return True while the group is open.
            bool draw(const Canvas& canvas, float y, float width, const std::string& name);

        private:
            std::set<std::string> closed_;
    };

    /// @brief Draws the frame of an entry and reads what the pointer did to it.
    /// @param marked True for the entry the rig holds.
    Press draw_tile(const Canvas& canvas, const Rect& box, bool marked);

    /// @brief Writes an entry's name, centred under its picture.
    /// @param above How far over the entry's lower edge it stands.
    void draw_tile_name(const Canvas& canvas, const Rect& box, const std::string& name,
                        bool marked, float above = 18.0f);

    /// @brief Says in a list that is `width` wide that nothing carries the text searched.
    void draw_nothing_found(const Canvas& canvas, float width);
} // namespace ui
