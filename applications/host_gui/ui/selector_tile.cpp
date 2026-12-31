/**************************************************************************/
/* selector_tile.cpp                                                      */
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
 * @file selector_tile.cpp
 * @brief Implements the frame and the name of an entry in the list of gear.
 * @author Mustafa Garip
 */

#include "ui/selector_tile.hpp"

#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the gap between two rows.
        constexpr float K_ROW_GAP = 8.0f;

        /// @brief Holds how far a wide picture stands inside its tile.
        constexpr float K_WIDE_MARGIN = 6.0f;
    } // namespace

    TileGrid TileGrid::with_wide_pictures(float width, float height) noexcept
    {
        TileGrid grid{width, {0.0f, height}};
        grid.picture.x = grid.tile(0).w - 2.0f * K_WIDE_MARGIN;
        return grid;
    }

    Rect TileGrid::tile(std::size_t place) const noexcept
    {
        const float column = 0.5f * (width + K_TILE_GAP);
        const float row = picture.y + K_TILE_FRAME;
        return {column * static_cast<float>(place % 2),
                (row + K_ROW_GAP) * static_cast<float>(place / 2), column - K_TILE_GAP, row};
    }

    Rect TileGrid::picture_in(const Rect& tile) const noexcept
    {
        return rect_around({tile.centre().x, tile.y + 10.0f + 0.5f * picture.y}, picture);
    }

    float TileGrid::height(std::size_t count) const noexcept
    {
        return static_cast<float>((count + 1) / 2) * (picture.y + K_TILE_FRAME + K_ROW_GAP);
    }

    bool TileHeadings::draw(const Canvas& canvas, float y, float width, const std::string& name)
    {
        const Rect rect{0.0f, y, width, 30.0f};
        const bool open = closed_.count(name) == 0;
        const Press press = press_area(canvas, name.c_str(), rect);
        canvas.fill(rect, press.hovered ? palette().button : palette().bar, 4.0f);
        canvas.text({rect.x + 12.0f, rect.centre().y}, name,
                    {FontFace::Condensed, 16.0f, palette().ink});
        draw_icon(canvas, open ? Icon::Up : Icon::Down, {rect.x + rect.w - 16.0f, rect.centre().y},
                  palette().dim);
        if (press.clicked)
        {
            open ? static_cast<void>(closed_.insert(name)) : static_cast<void>(closed_.erase(name));
        }
        return open;
    }

    Press draw_tile(const Canvas& canvas, const Rect& box, bool marked)
    {
        const Press press = press_area(canvas, "entry", box);
        if (marked)
        {
            canvas.fill(box, palette().well, 6.0f);
            canvas.outline(box, palette().accent, 6.0f, 1.8f);
        }
        else if (press.hovered)
        {
            canvas.fill(box, with_opacity(palette().ink, 0.07f), 6.0f);
        }
        return press;
    }

    void draw_tile_name(const Canvas& canvas, const Rect& box, const std::string& name,
                        bool marked, float above)
    {
        canvas.text_within({box.centre().x, box.y + box.h - above}, box.w - 12.0f, name,
                           {FontFace::Condensed, 16.0f,
                            marked ? palette().accent : palette().ink, Align::Centre});
    }

    void draw_nothing_found(const Canvas& canvas, float width)
    {
        canvas.text({0.5f * width, 40.0f}, "Nothing by that name here.",
                    {FontFace::Regular, 15.0f, palette().dim, Align::Centre});
    }
} // namespace ui
