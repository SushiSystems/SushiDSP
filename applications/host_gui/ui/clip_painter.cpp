/**************************************************************************/
/* clip_painter.cpp                                                       */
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
 * @file clip_painter.cpp
 * @brief Implements how a clip and its waveform are drawn.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/clip_painter.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>

#include <imgui.h>

#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the height of the line with the clip's name, in a clip high enough for it.
        constexpr float K_NAME_HEIGHT = 16.0f;
        constexpr float K_LEAST_NAMED_HEIGHT = 40.0f;

        /// @brief Returns what a clip says beside its name: that its file is missing or still read,
        /// or its level when that is not zero.
        std::string note_of(const ClipPlacement& clip, const StoredTake* take)
        {
            if (take != nullptr && take->state == TakeState::Missing)
            {
                return "  file missing";
            }
            if (take == nullptr || take->state == TakeState::Reading)
            {
                return "  reading";
            }
            if (std::fabs(clip.level_db) < 0.05f)
            {
                return "";
            }
            char level[24];
            std::snprintf(level, sizeof(level), "  %+.1f dB", clip.level_db);
            return level;
        }

        /// @brief Shades the corner a fade takes from a clip and draws its line and its handle.
        /// @param edge The x of the clip's edge.
        /// @param tip The x the fade reaches.
        void draw_fade(const Canvas& canvas, const Rect& rect, float edge, float tip)
        {
            const Palette& colors = palette();
            const float bottom = rect.y + rect.h;
            if (std::fabs(tip - edge) > 1.0f)
            {
                canvas.draw()->AddTriangleFilled(canvas.at({edge, rect.y}), canvas.at({tip, rect.y}),
                                                 canvas.at({edge, bottom}),
                                                 to_imu32(with_opacity(colors.well, 0.6f)));
                canvas.line({edge, bottom}, {tip, rect.y}, with_opacity(colors.ink, 0.7f), 1.2f);
            }
            canvas.disc({tip, rect.y + 3.0f}, 3.0f, colors.ink);
        }
    } // namespace

    std::string clip_name(const ClipPlacement& clip)
    {
        const std::string stem = std::filesystem::u8path(clip.path).stem().u8string();
        return stem.empty() ? "clip" : stem;
    }

    void draw_wave(const Canvas& canvas, const Rect& rect, Vec2 visible, const WavePicture& wave,
                   Color color)
    {
        const float from = std::max(rect.x, visible.x);
        const float to = std::min(rect.x + rect.w, visible.y);
        const float unit = 1.0f / canvas.scale();
        const int columns = static_cast<int>((to - from) * canvas.scale());
        if (columns <= 0)
        {
            return;
        }
        ImDrawList* const draw = canvas.draw();
        const ImU32 paint = to_imu32(color);
        const float middle = rect.y + 0.5f * rect.h;
        const float reach = 0.5f * rect.h;
        draw->PrimReserve(6 * columns, 4 * columns);
        for (int column = 0; column < columns; ++column)
        {
            const float x = from + unit * static_cast<float>(column);
            const double begin = static_cast<double>(x - rect.x) * wave.frames_per_unit;
            const double end = begin + static_cast<double>(unit) * wave.frames_per_unit;
            const WaveExtent extent =
                wave.peaks.over(wave.first_frame + static_cast<std::uint64_t>(begin),
                                wave.first_frame + static_cast<std::uint64_t>(end));
            const float high = std::clamp(extent.high * wave.gain, -1.0f, 1.0f);
            const float low = std::clamp(extent.low * wave.gain, -1.0f, 1.0f);
            const ImVec2 top = canvas.at({x, middle - high * reach});
            const ImVec2 bottom = canvas.at({x, middle - low * reach});
            draw->PrimRect(top, ImVec2(top.x + 1.0f, std::max(bottom.y, top.y + 1.0f)), paint);
        }
    }

    void draw_clip(const Canvas& canvas, const ClipPlacement& clip, const ClipBox& box,
                   Vec2 visible, const TimelineScale& scale, const ClipLook& look)
    {
        const Palette& colors = palette();
        const Rect& rect = box.rect;
        const float from = std::max(rect.x, visible.x - 8.0f);
        const float to = std::min(rect.x + rect.w, visible.y + 8.0f);
        if (to <= from)
        {
            return;
        }
        const Rect shown{from, rect.y, to - from, rect.h};
        const bool is_missing = look.take != nullptr && look.take->state == TakeState::Missing;
        const Color tint = is_missing ? colors.refusal : look.color;
        const float strength = look.is_heard ? 1.0f : 0.35f;
        canvas.fill(shown, mix(colors.well, tint, 0.42f * strength), 4.0f);

        const bool is_named = rect.h >= K_LEAST_NAMED_HEIGHT;
        const float head = is_named ? K_NAME_HEIGHT : 0.0f;
        if (look.take != nullptr && look.take->peaks != nullptr)
        {
            const WavePicture wave{*look.take->peaks, box.take_offset,
                                   1.0 / scale.pixels_per_frame(),
                                   std::pow(10.0f, clip.level_db / 20.0f)};
            draw_wave(canvas, {rect.x, rect.y + head, rect.w, rect.h - head - 2.0f}, visible, wave,
                      mix(tint, colors.ink, 0.35f * strength));
        }
        if (is_named)
        {
            canvas.fill({shown.x, shown.y, shown.w, K_NAME_HEIGHT}, with_opacity(tint, 0.55f), 4.0f);
            canvas.text_within({std::max(rect.x, visible.x) + 7.0f, rect.y + 0.5f * K_NAME_HEIGHT},
                               to - std::max(rect.x, visible.x) - 14.0f,
                               clip_name(clip) + note_of(clip, look.take),
                               {FontFace::Condensed, 13.0f, colors.ink});
        }

        const auto units = [&scale](std::uint64_t frames)
        {
            return static_cast<float>(static_cast<double>(frames) * scale.pixels_per_frame());
        };
        if (box.has_begin && (look.is_selected || clip.fade_in_frames > 0))
        {
            draw_fade(canvas, rect, rect.x, rect.x + units(clip.fade_in_frames));
        }
        if (box.has_end && (look.is_selected || clip.fade_out_frames > 0))
        {
            draw_fade(canvas, rect, rect.x + rect.w,
                      rect.x + rect.w - units(clip.fade_out_frames));
        }
        canvas.outline(shown, look.is_selected ? colors.ink : with_opacity(tint, 0.9f * strength),
                       4.0f, look.is_selected ? 2.0f : 1.0f);
    }
} // namespace ui
