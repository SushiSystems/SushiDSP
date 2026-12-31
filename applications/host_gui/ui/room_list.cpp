/**************************************************************************/
/* room_list.cpp                                                          */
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
 * @file room_list.cpp
 * @brief Implements the list of the rooms a cabinet can stand in.
 * @author Mustafa Garip
 */

#include "ui/room_list.hpp"

#include <imgui.h>

#include "ui/region.hpp"
#include "ui/room_picture.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        constexpr float K_HEADING = 34.0f;
        constexpr float K_CROSS = 22.0f;

        /// @brief Holds the height of a room's picture.
        constexpr float K_PICTURE = 76.0f;
    } // namespace

    void RoomList::draw_saved(const Canvas& list, const TileGrid& grid, std::size_t place,
                              const RoomMark& mark, const SavedRoom& room, RoomChoice& choice)
    {
        const Rect box = grid.tile(place);
        const bool is_asked = asked_ == room.path;
        const bool marked = mark.saved == room.path;
        ImGui::PushID(room.path.c_str());
        // The cross lies over the tile and takes the pointer first.
        ImGui::SetNextItemAllowOverlap();
        const Press press = draw_tile(list, box, marked);
        tip("Move into " + room.name);
        draw_room_picture(list, grid.picture_in(box), room.arrangement);
        draw_tile_name(list, box, is_asked ? "Delete it?" : room.name, marked);
        const Rect cross{box.x + box.w - K_CROSS - 4.0f, box.y + 4.0f, K_CROSS, K_CROSS};
        const Press pressed_cross = press_area(list, "delete", cross);
        tip(is_asked ? "Click again to delete the room's file" : "Delete the room");
        const Palette& colors = palette();
        draw_icon(list, Icon::Close, cross.centre(),
                  is_asked                ? colors.refusal
                  : pressed_cross.hovered ? colors.ink
                                          : colors.dim);
        ImGui::PopID();
        if (pressed_cross.clicked)
        {
            if (is_asked)
            {
                choice.removed = room.path;
            }
            asked_ = is_asked ? "" : room.path;
        }
        else if (press.clicked)
        {
            asked_.clear();
            choice.saved = room.path;
        }
    }

    RoomChoice RoomList::draw(const Canvas& canvas, const Rect& rect, const RoomMark& mark,
                              const std::vector<SavedRoom>& saved)
    {
        using namespace SushiDSP::room;
        const TileGrid grid = TileGrid::with_wide_pictures(rect.w - K_LIST_SCROLL_SPACE, K_PICTURE);
        const float yours = grid.height(K_ROOM_KIND_COUNT) + K_HEADING;
        const Region region(canvas, "rooms", rect,
                            {0.0f, yours + (saved.empty() ? 30.0f : grid.height(saved.size()))});
        const Canvas& list = region.canvas();
        RoomChoice choice;
        for (std::size_t index = 0; index < K_ROOM_KIND_COUNT; ++index)
        {
            const auto kind = static_cast<RoomKind>(index);
            const RoomPreset& preset = room_preset(kind);
            const Rect box = grid.tile(index);
            const bool marked = mark.shipped == kind;
            ImGui::PushID(static_cast<int>(index));
            const Press press = draw_tile(list, box, marked);
            tip(preset.description);
            draw_room_picture(list, grid.picture_in(box), kind);
            draw_tile_name(list, box, preset.name, marked);
            ImGui::PopID();
            if (press.clicked)
            {
                choice.shipped = kind;
            }
        }
        list.text({4.0f, yours - 0.5f * K_HEADING}, "Yours",
                  {FontFace::Condensed, 16.0f, palette().ink});
        if (saved.empty())
        {
            list.text_within({4.0f, yours + 8.0f}, rect.w - 12.0f,
                             "The save button over the room keeps it here.",
                             {FontFace::Regular, 13.0f, palette().dim});
        }
        for (std::size_t index = 0; index < saved.size(); ++index)
        {
            draw_saved(list.moved({0.0f, yours}), grid, index, mark, saved[index], choice);
        }
        return choice;
    }
} // namespace ui
