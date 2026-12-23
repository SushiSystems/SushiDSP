/**************************************************************************/
/* clip_painter.hpp                                                       */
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
 * @file clip_painter.hpp
 * @brief Declares how a clip and its waveform are drawn.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <string>

#include "arrangement.hpp"
#include "take_store.hpp"
#include "ui/canvas.hpp"
#include "ui/clip_boxes.hpp"
#include "ui/geometry.hpp"
#include "ui/timeline_scale.hpp"
#include "wave_peaks.hpp"

namespace ui
{
    /// @brief Holds a waveform and the part of it a rectangle shows.
    struct WavePicture
    {
            const WavePeaks& peaks;          ///< Holds the waveform.
            std::uint64_t first_frame = 0;   ///< Holds the frame at the rectangle's left edge.
            double frames_per_unit = 1.0;    ///< Holds how many frames a design unit covers.
            float gain = 1.0f;               ///< Holds what the waveform is multiplied by.
    };

    /// @brief Draws a waveform across a rectangle, one column a pixel.
    /// @param visible Holds the first and the last x to draw.
    void draw_wave(const Canvas& canvas, const Rect& rect, Vec2 visible, const WavePicture& wave,
                   Color color);

    /// @brief Holds how a clip is shown.
    struct ClipLook
    {
            Color color = 0;                  ///< Holds its lane's colour.
            bool is_selected = false;         ///< Marks it as selected.
            bool is_heard = true;             ///< False for a take that another one covers.
            const StoredTake* take = nullptr; ///< Holds what is known of its file.
    };

    /// @brief Draws a stretch of a clip: its face, its waveform, its fades and its name.
    /// @param visible Holds the first and the last x to draw.
    void draw_clip(const Canvas& canvas, const ClipPlacement& clip, const ClipBox& box,
                   Vec2 visible, const TimelineScale& scale, const ClipLook& look);

    /// @brief Names a clip after its file.
    std::string clip_name(const ClipPlacement& clip);
} // namespace ui
