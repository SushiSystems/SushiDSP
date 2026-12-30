/**************************************************************************/
/* microphone_list.cpp                                                    */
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
 * @file microphone_list.cpp
 * @brief Draws the list of the shipped microphones.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/microphone_list.hpp"

#include <cstddef>
#include <string>

#include <imgui.h>

#include "ui/microphone_picture.hpp"
#include "ui/region.hpp"
#include "ui/room_drag.hpp"
#include "ui/selector_tile.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    std::optional<SushiDSP::room::MicrophoneKind>
    draw_microphone_list(const Canvas& canvas, const Rect& rect,
                         std::optional<SushiDSP::room::MicrophoneKind> marked)
    {
        using namespace SushiDSP::room;
        constexpr float K_ROW = 96.0f;
        const Region region(canvas, "microphones", rect,
                            {0.0f, K_ROW * static_cast<float>(K_MICROPHONE_KIND_COUNT) + 60.0f});
        const Canvas& list = region.canvas();
        std::optional<MicrophoneKind> clicked;
        float y = 0.0f;
        for (std::size_t index = 0; index < K_MICROPHONE_KIND_COUNT; ++index)
        {
            const auto kind = static_cast<MicrophoneKind>(index);
            const MicrophonePreset& preset = microphone_preset(kind);
            const Rect box{0.0f, y, rect.w - K_LIST_SCROLL_SPACE, K_ROW - 8.0f};
            const bool is_marked = marked == kind;
            ImGui::PushID(static_cast<int>(index));
            const Press press = draw_tile(list, box, is_marked);
            offer_microphone(list, kind);
            tip(std::string("Drag into the room. On-axis curve: ") + preset.citation);
            draw_microphone_picture(list, {box.x + 7.0f, box.y + 6.0f, 64.0f, box.h - 12.0f}, kind);
            list.text_within(
                {box.x + 84.0f, box.centre().y - 11.0f}, box.w - 94.0f, preset.name,
                {FontFace::Condensed, 17.0f, is_marked ? palette().accent : palette().ink});
            list.text_within({box.x + 84.0f, box.centre().y + 11.0f}, box.w - 94.0f,
                             preset.transducer,
                             {FontFace::Regular, 13.0f, palette().dim});
            ImGui::PopID();
            if (press.clicked)
            {
                clicked = kind;
            }
            y += K_ROW;
        }
        list.text_within({4.0f, y + 14.0f}, rect.w - 12.0f,
                         marked.has_value() ? "A click gives it to the selected mic."
                                            : "Drag one into the room.",
                         {FontFace::Regular, 13.0f, palette().dim});
        return clicked;
    }
} // namespace ui
