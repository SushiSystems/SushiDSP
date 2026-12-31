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

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

#include <imgui.h>

#include "ui/gear_filter.hpp"
#include "ui/microphone_picture.hpp"
#include "ui/region.hpp"
#include "ui/room_drag.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::room::MicrophoneKind;

        /// @brief Holds the size of each picture, that of a pedal's.
        constexpr Vec2 K_PICTURE{100.0f, 95.0f};

        /// @brief Holds the heading over the microphones of one transducer.
        struct Heading
        {
                const char* transducer; ///< Names the transducer as the model does.
                const char* name;       ///< Holds the heading.
        };

        /// @brief Lists the headings in their order.
        constexpr std::array<Heading, 3> K_HEADINGS{
            {{"dynamic", "Dynamic"}, {"condenser", "Condenser"}, {"ribbon", "Ribbon"}}};

        /// @brief Finds the microphones under a heading whose names carry the text searched.
        std::vector<MicrophoneKind> microphones_under(const Heading& heading,
                                                      const std::string& search)
        {
            std::vector<MicrophoneKind> kinds;
            for (std::size_t index = 0; index < SushiDSP::room::K_MICROPHONE_KIND_COUNT; ++index)
            {
                const auto kind = static_cast<MicrophoneKind>(index);
                const SushiDSP::room::MicrophonePreset& preset =
                    SushiDSP::room::microphone_preset(kind);
                if (std::string(preset.transducer) == heading.transducer &&
                    carries(preset.name, search))
                {
                    kinds.push_back(kind);
                }
            }
            return kinds;
        }

        /// @brief Draws the microphones of one heading.
        /// @param clicked Receives the kind that was clicked.
        /// @return The height it took.
        float draw_group(const Canvas& list, float width, const std::vector<MicrophoneKind>& kinds,
                         std::optional<MicrophoneKind> marked,
                         std::optional<MicrophoneKind>& clicked)
        {
            const TileGrid grid{width, K_PICTURE};
            for (std::size_t place = 0; place < kinds.size(); ++place)
            {
                const MicrophoneKind kind = kinds[place];
                const SushiDSP::room::MicrophonePreset& preset =
                    SushiDSP::room::microphone_preset(kind);
                const Rect box = grid.tile(place);
                const bool is_marked = marked == kind;
                ImGui::PushID(static_cast<int>(kind));
                const Press press = draw_tile(list, box, is_marked);
                offer_microphone(list, kind);
                const std::string use = marked.has_value()
                                            ? "Drag into the room, or click to give it to the "
                                              "selected microphone"
                                            : "Drag into the room";
                tip(use + ". On-axis curve: " + preset.citation);
                draw_microphone_picture(list, grid.picture_in(box), kind);
                draw_tile_name(list, box, preset.name, is_marked);
                if (press.clicked)
                {
                    clicked = kind;
                }
                ImGui::PopID();
            }
            return grid.height(kinds.size());
        }
    } // namespace

    std::optional<MicrophoneKind> MicrophoneList::draw(const Canvas& canvas, const Rect& rect,
                                                       const ListedMicrophones& listed)
    {
        const Region region(canvas, "microphones", rect, {0.0f, std::max(height_, 1.0f)});
        const Canvas& list = region.canvas();
        const float width = rect.w - K_LIST_SCROLL_SPACE;
        std::optional<MicrophoneKind> clicked;
        float y = 0.0f;
        for (const Heading& heading : K_HEADINGS)
        {
            const std::vector<MicrophoneKind> kinds = microphones_under(heading, listed.search);
            if (kinds.empty())
            {
                continue;
            }
            const bool open = headings_.draw(list, y, width, heading.name);
            y += TileHeadings::K_STEP;
            if (open)
            {
                y += draw_group(list.moved({0.0f, y}), width, kinds, listed.marked, clicked) + 6.0f;
            }
        }
        if (y == 0.0f)
        {
            draw_nothing_found(list, rect.w);
            y = 80.0f;
        }
        height_ = y;
        return clicked;
    }
} // namespace ui
