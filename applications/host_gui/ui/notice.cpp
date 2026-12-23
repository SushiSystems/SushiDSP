/**************************************************************************/
/* notice.cpp                                                             */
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
 * @file notice.cpp
 * @brief Implements the short message over the window.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/notice.hpp"

#include <algorithm>

#include <imgui.h>

#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds how long a message stays, in seconds; a refusal stays longer.
        constexpr double K_DONE_S = 3.5;
        constexpr double K_REFUSED_S = 9.0;

        /// @brief Holds the last part of that time, in which it fades, in seconds.
        constexpr double K_FADE_S = 0.5;
    } // namespace

    void Notice::say(const std::string& text, Tone tone)
    {
        if (text.empty())
        {
            return;
        }
        text_ = text;
        tone_ = tone;
        until_ = ImGui::GetTime() + (tone == Tone::Refused ? K_REFUSED_S : K_DONE_S);
    }

    void Notice::draw(const Canvas& canvas, Vec2 centre, float most_width)
    {
        const double left = until_ - ImGui::GetTime();
        if (text_.empty() || left <= 0.0)
        {
            return;
        }
        const Palette& colors = palette();
        const TextStyle style{FontFace::Regular, 15.5f, colors.ink, Align::Centre};
        const float width = std::min(canvas.text_width(text_, style) + 56.0f, most_width);
        const Rect box = rect_around(centre, {width, 40.0f});
        const Canvas faded =
            canvas.faded(static_cast<float>(std::clamp(left / K_FADE_S, 0.0, 1.0)));
        faded.fill({box.x, box.y + 3.0f, box.w, box.h}, rgba(0, 0, 0, 90), 6.0f);
        faded.fill(box, colors.bar, 6.0f);
        faded.outline(box, colors.edge, 6.0f);
        faded.fill({box.x, box.y, 5.0f, box.h},
                   tone_ == Tone::Refused ? colors.refusal : colors.meter, 2.5f);
        const bool cut = faded.text_within(centre, box.w - 40.0f, text_, style);
        const Press press = press_area(canvas, "notice", box);
        if (cut)
        {
            tip(text_);
        }
        if (press.clicked)
        {
            until_ = 0.0;
        }
    }
} // namespace ui
