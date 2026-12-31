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
        /// @brief Draws the shipped gear of one heading.
        /// @param chosen Receives the gear that was double clicked.
        /// @return The height it took.
        float draw_group(const Canvas& list, float width, const GearGroup& group,
                         const ListedGear& listed, std::optional<std::size_t>& chosen)
        {
            const TileGrid grid{width, listed.picture};
            for (std::size_t place = 0; place < group.items.size(); ++place)
            {
                const std::size_t index = group.items[place];
                const GearItem& item = gear_catalogue()[index];
                const Rect box = grid.tile(place);
                const bool marked = listed.marked == index;
                ImGui::PushID(static_cast<int>(index));
                const Press press = draw_tile(list, box, marked);
                offer_gear(list, index);
                tip("Drag to the chain, or double-click to add");
                GearDrawing drawing;
                drawing.item = &item;
                draw_gear(list, grid.picture_in(box), drawing);
                draw_tile_name(list, box, item.name, marked);
                if (press.doubled)
                {
                    chosen = index;
                }
                ImGui::PopID();
            }
            return grid.height(group.items.size());
        }
    } // namespace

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
            const bool open = headings_.draw(list, y, width, group.name);
            y += TileHeadings::K_STEP;
            if (open)
            {
                y += draw_group(list.moved({0.0f, y}), width, group, listed, choice.gear) + 6.0f;
            }
        }
        if (!baked.empty())
        {
            const bool open = headings_.draw(list, y, width, "Baked");
            y += TileHeadings::K_STEP;
            if (open)
            {
                y += baked_.draw(list.moved({0.0f, y}), width, listed.packages, baked,
                                 choice.package);
            }
        }
        if (groups.empty() && baked.empty())
        {
            draw_nothing_found(list, rect.w);
            y = 80.0f;
        }
        height_ = y;
        return choice;
    }
} // namespace ui
