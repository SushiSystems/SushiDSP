/**************************************************************************/
/* studio_bar.cpp                                                         */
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
 * @file studio_bar.cpp
 * @brief Implements the bar under the studio.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/studio_bar.hpp"

#include <cstddef>
#include <optional>
#include <string>

#include <imgui.h>

#include "ui/gear_controls.hpp"
#include "ui/gear_view.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    void draw_studio_bar(const Canvas& canvas, Vec2 size, const StudioStage& stage,
                         StudioSelection& selection, const StudioBarParts& around, Page& page)
    {
        const Palette& colors = palette();
        const float top = size.y - K_GEAR_BAR_HEIGHT;
        const float middle = top + 0.5f * K_GEAR_BAR_HEIGHT;
        canvas.fill({0.0f, top, size.x, K_GEAR_BAR_HEIGHT}, colors.bar);
        canvas.fill({0.0f, top, size.x, 1.0f}, colors.edge);
        if (icon_button(canvas, "mixer", {size.x - 60.0f, top + 7.0f, 46.0f, 38.0f}, Icon::Mixer,
                        false, "Mix the microphones"))
        {
            page = Page::Mixer;
        }
        const std::optional<SlotId> cabinet = around.chain.selected();
        const std::optional<StageAddress> address =
            cabinet.has_value() ? around.chain.topology().find(*cabinet) : std::nullopt;
        if (!address.has_value() || address->kind != StageKind::Cabinet)
        {
            return;
        }
        const RigTopology& topology = around.chain.topology();
        const std::size_t current = topology.cabinet_room(address->lane);
        std::size_t company = 0;
        for (std::size_t lane = 0; lane < RigTopology::K_MAX_LANES; ++lane)
        {
            const StageAddress stage{StageKind::Cabinet, lane};
            company += topology.is_open(stage) && !topology.stage(stage).empty() &&
                               topology.cabinet_room(lane) == current
                           ? 1
                           : 0;
        }
        float x = 0.5f * size.x + 40.0f;
        canvas.text({x, middle}, "Stands in", {FontFace::Condensed, 15.0f, colors.dim});
        x += 66.0f;
        std::optional<std::size_t> wanted;
        for (std::size_t room = 0; room < stage.rooms().size(); ++room)
        {
            ImGui::PushID(static_cast<int>(room));
            const std::string label = std::to_string(room + 1) + "  " + stage.name_of(room);
            const bool here = room == current;
            if (text_button(canvas, "stand", {x, middle - 16.0f, 118.0f, 32.0f}, label,
                            here ? std::optional<Color>(colors.first_cable) : std::nullopt,
                            here ? "The cabinet stands in this room" : "Move the cabinet here") &&
                !here)
            {
                wanted = room;
            }
            ImGui::PopID();
            x += 122.0f;
        }
        if (company > 1 && x + 100.0f < size.x - 70.0f &&
            text_button(canvas, "isolate", {x, middle - 16.0f, 96.0f, 32.0f}, "+ Isolate",
                        std::nullopt, "Give the cabinet a room of its own"))
        {
            wanted = stage.rooms().size();
        }
        const Rect bar{0.5f * size.x - 330.0f, middle - 19.0f, 330.0f, 38.0f};
        gear_bar(canvas, bar, "Cabinet", around.slots, around.chain, *cabinet);
        if (wanted.has_value())
        {
            around.rooms.move_cabinet(address->lane, *wanted);
            selection.room = topology.cabinet_room(address->lane);
            selection.only = selection.only.has_value()
                                 ? std::optional<std::size_t>(selection.room)
                                 : std::nullopt;
        }
    }
} // namespace ui
