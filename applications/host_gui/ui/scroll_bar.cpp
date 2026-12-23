/**************************************************************************/
/* scroll_bar.cpp                                                         */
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
 * @file scroll_bar.cpp
 * @brief Implements the bar that scrolls the timeline.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/scroll_bar.hpp"

#include <algorithm>

#include <imgui.h>

#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    void draw_scroll_bar(const Canvas& canvas, const Rect& rect, TimelineScale& scale,
                         std::uint64_t song_end)
    {
        constexpr float K_LEAST_HANDLE = 28.0f;
        const Palette& colors = palette();
        const double view = static_cast<double>(rect.w) / scale.pixels_per_frame();
        const double at = static_cast<double>(scale.scroll_frames());
        // The bar always reaches a view past the song, so there is room to go on.
        const double whole = std::max(static_cast<double>(song_end), at) + view;
        const float width =
            std::clamp(static_cast<float>(view / whole) * rect.w, K_LEAST_HANDLE, rect.w);
        const double travel = static_cast<double>(std::max(rect.w - width, 1.0f));
        const float left = static_cast<float>(at / (whole - view + 1.0) * travel);

        const Press press = press_area(canvas, "scroll_bar", rect);
        if (press.held)
        {
            const float moved = ImGui::GetIO().MouseDelta.x / canvas.scale();
            const double frames =
                at + static_cast<double>(moved) / travel * (whole - view + 1.0);
            scale.set_scroll_frames(frames > 0.0 ? static_cast<std::uint64_t>(frames) : 0u);
        }
        canvas.fill(rect, colors.well, 5.0f);
        canvas.fill({rect.x + left, rect.y + 2.0f, width, rect.h - 4.0f},
                    mix(colors.button, colors.ink, press.held ? 0.4f : press.hovered ? 0.3f : 0.18f),
                    4.0f);
    }
} // namespace ui
