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
} // namespace ui
