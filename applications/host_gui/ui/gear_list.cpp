/**************************************************************************/
/* gear_list.cpp                                                          */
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
 * @file gear_list.cpp
 * @brief Draws the list of the gear of one kind.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/gear_list.hpp"

#include <algorithm>

#include <imgui.h>

#include "gear_catalogue.hpp"
#include "ui/gear_art.hpp"
#include "ui/gear_drag.hpp"
#include "ui/region.hpp"
#include "ui/selector_tile.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Draws the shipped gear of one heading, two in a row.
        /// @param chosen Receives the gear that was double clicked.
        /// @return The height it took.
        float draw_group(const Canvas& list, float width, const GearGroup& group,
                         const ListedGear& listed, std::optional<std::size_t>& chosen)
        {
            const float column = 0.5f * (width + K_TILE_GAP);
            const float row_height = listed.picture.y + 46.0f;
            float y = 0.0f;
            for (std::size_t place = 0; place < group.items.size(); ++place)
            {
                const std::size_t index = group.items[place];
                const GearItem& item = gear_catalogue()[index];
                const Rect box{column * static_cast<float>(place % 2), y, column - K_TILE_GAP,
                               row_height};
                const bool marked = listed.marked == index;
                ImGui::PushID(static_cast<int>(index));
                const Press press = draw_tile(list, box, marked);
                offer_gear(list, index);
                tip("Drag to the chain, or double-click to add");
                GearDrawing drawing;
                drawing.item = &item;
                draw_gear(list,
                          rect_around({box.centre().x, box.y + 10.0f + 0.5f * listed.picture.y},
                                      listed.picture),
                          drawing);
                draw_tile_name(list, box, item.name, marked);
                if (press.doubled)
                {
                    chosen = index;
                }
                ImGui::PopID();
                if (place % 2 == 1 || place + 1 == group.items.size())
                {
                    y += row_height + 8.0f;
                }
            }
            return y;
        }
    } // namespace

    bool GearList::draw_heading(const Canvas& canvas, const Rect& rect, const std::string& name)
    {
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

    GearChoice GearList::draw(const Canvas& canvas, const Rect& rect, const ListedGear& listed)
    {
        const std::vector<GearGroup> groups =
            filter_gear(gear_catalogue(), listed.kind, listed.search);
        const std::vector<std::size_t> baked =
            filter_packages(listed.packages, listed.kind, listed.search);
        const Region region(canvas, "gear", rect, {0.0f, std::max(height_, 1.0f)});
        const Canvas& list = region.canvas();
        const float width = rect.w - K_LIST_SCROLL_SPACE;
        GearChoice choice;
        float y = 0.0f;
        for (const GearGroup& group : groups)
        {
            const bool open = draw_heading(list, {0.0f, y, width, 30.0f}, group.name);
            y += 40.0f;
            if (open)
            {
                y += draw_group(list.moved({0.0f, y}), width, group, listed, choice.gear) + 6.0f;
            }
        }
        if (!baked.empty())
        {
            const bool open = draw_heading(list, {0.0f, y, width, 30.0f}, "Baked");
            y += 40.0f;
            if (open)
            {
                y += baked_.draw(list.moved({0.0f, y}), width, listed.packages, baked,
                                 choice.package);
            }
        }
        if (groups.empty() && baked.empty())
        {
            list.text({0.5f * rect.w, 40.0f}, "Nothing by that name here.",
                      {FontFace::Regular, 15.0f, palette().dim, Align::Centre});
            y = 80.0f;
        }
        height_ = y;
        return choice;
    }
} // namespace ui
