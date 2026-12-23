/**************************************************************************/
/* scroll_bar.hpp                                                         */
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
 * @file scroll_bar.hpp
 * @brief Declares the bar that scrolls the timeline.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/timeline_scale.hpp"

namespace ui
{
    /// @brief Draws a bar whose handle stands for the part of the song in view, and scrolls the
    /// timeline while the pointer holds it.
    /// @param rect Holds the bar, as wide as the view it scrolls.
    /// @param song_end The frame the song ends at.
    void draw_scroll_bar(const Canvas& canvas, const Rect& rect, TimelineScale& scale,
                         std::uint64_t song_end);
} // namespace ui
