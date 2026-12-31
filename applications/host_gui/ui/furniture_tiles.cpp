/**************************************************************************/
/* furniture_tiles.cpp                                                    */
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
 * @file furniture_tiles.cpp
 * @brief Draws the furniture and the people that are dragged into a room.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/furniture_tiles.hpp"

#include <cstddef>
#include <string>

#include <imgui.h>

#include <SushiDSP/nodes/room/furniture.hpp>

#include "ui/region.hpp"
#include "ui/room_drag.hpp"
#include "ui/room_picture.hpp"
#include "ui/selector_tile.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    void draw_furniture_tiles(const Canvas& canvas, const Rect& rect)
    {
        using namespace SushiDSP::room;
        constexpr float K_PICTURE = 72.0f;
        const TileGrid grid = TileGrid::with_wide_pictures(rect.w - K_LIST_SCROLL_SPACE, K_PICTURE);
        const float height = grid.height(K_FURNITURE_COUNT);
        const Region region(canvas, "furniture", rect, {0.0f, height + 30.0f});
        const Canvas& list = region.canvas();
        for (std::size_t index = 0; index < K_FURNITURE_COUNT; ++index)
        {
            const auto item = static_cast<FurnitureId>(index);
            const Rect box = grid.tile(index);
            ImGui::PushID(static_cast<int>(index));
            draw_tile(list, box, false);
            offer_furniture(list, item);
            tip(std::string("Drag into the room: ") + furniture(item).name);
            draw_furniture_picture(list, grid.picture_in(box), item);
            draw_tile_name(list, box, furniture(item).name, false);
            ImGui::PopID();
        }
        list.text_within({4.0f, height + 8.0f}, rect.w - 12.0f, "Drag one into the room.",
                         {FontFace::Regular, 13.0f, palette().dim});
    }
} // namespace ui
