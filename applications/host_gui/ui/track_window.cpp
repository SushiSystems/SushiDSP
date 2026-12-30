/**************************************************************************/
/* track_window.cpp                                                       */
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
 * @file track_window.cpp
 * @brief Implements the window with the whole strip of the selected track.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/track_window.hpp"

#include <cstdio>
#include <filesystem>
#include <string>

#include <imgui.h>

#include "ui/knob_math.hpp"
#include "ui/number_entry.hpp"
#include "ui/strip_controls.hpp"
#include "ui/theme.hpp"
#include "ui/tool_window.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the space left and right of what the window shows.
        constexpr float K_SIDE = 14.0f;

        /// @brief Lists the levels marked beside the fader, in decibels.
        constexpr float K_MARKS[] = {12.0f, 0.0f, -12.0f, -24.0f, -40.0f, -60.0f};

        /// @brief Names a track's rig after its preset.
        std::string rig_name(const TrackList& tracks, std::size_t track)
        {
            const std::string stem =
                std::filesystem::u8path(tracks.preset_path(track)).stem().u8string();
            return stem.empty() ? "Rig without a preset" : stem;
        }
    } // namespace

    void TrackWindow::draw_strip(const Canvas& canvas, const Rect& rect, const Surroundings& around,
                                 std::size_t track, float peak)
    {
        const Palette& colors = palette();
        TrackStrip strip = around.tracks.strip(track);
        const Vec2 pan{rect.x + 34.0f, rect.y + 44.0f};
        canvas.text({pan.x, rect.y + 6.0f}, "Pan",
                    {FontFace::Condensed, 14.0f, colors.dim, Align::Centre});
        bool changed = knob(canvas, "pan", pan, 22.0f, panel_knob_skin(), K_TRACK_PAN, strip.pan,
                            K_PAN_FORM);
        changed = value_reading(canvas, "pan_number", {pan.x, pan.y + 38.0f},
                                pan_text(K_TRACK_PAN, strip.pan),
                                {FontFace::Regular, 13.0f, colors.ink, Align::Centre}, K_TRACK_PAN,
                                strip.pan, K_PAN_FORM) ||
                  changed;

        const float middle = rect.x + 0.66f * rect.w;
        const Rect way{middle - 17.0f, rect.y, 34.0f, rect.h - 58.0f};
        for (const float mark : K_MARKS)
        {
            const float y = fader_y(way, value_to_normalized(K_TRACK_LEVEL, mark));
            char text[8];
            std::snprintf(text, sizeof(text), "%+.0f", static_cast<double>(mark));
            canvas.text({middle - 24.0f, y}, mark == 0.0f ? "0" : text,
                        {FontFace::Regular, 11.5f, colors.dim, Align::Right});
        }
        changed = fader(canvas, "level", way, around.lanes.track_color(track),
                        with_opacity(colors.edge, 0.0f), K_TRACK_LEVEL, strip.level_db) ||
                  changed;
        level_meter(canvas, {middle + 28.0f, way.y, 8.0f, way.h}, level_.update(peak));
        changed = value_reading(canvas, "level_number", {middle, rect.y + rect.h - 44.0f},
                                value_text(K_TRACK_LEVEL, strip.level_db),
                                {FontFace::SemiBold, 14.0f, colors.ink, Align::Centre},
                                K_TRACK_LEVEL, strip.level_db) ||
                  changed;
        if (changed)
        {
            around.tracks.set_strip(track, strip);
        }
        draw_track_switches(canvas, {rect.x, rect.y + rect.h - 28.0f, rect.w, 28.0f},
                            around.tracks, around.lanes, track);
    }

    std::optional<Command> TrackWindow::draw(const Canvas& page, Vec2 corner,
                                             const Surroundings& around, float peak, bool& is_open)
    {
        const Palette& colors = palette();
        const std::size_t track = around.tracks.selected();
        const std::string number = "Track " + std::to_string(track + 1);
        const ToolWindow window(page, number + "###track_window",
                                {corner.x, corner.y, K_SIZE.x, K_SIZE.y}, is_open);
        const Canvas& canvas = window.canvas();
        const float width = K_SIZE.x - 2.0f * K_SIDE;
        canvas.fill({0.0f, 0.0f, K_SIZE.x, K_SIZE.y}, colors.panel);
        canvas.fill({0.0f, 0.0f, K_SIZE.x, 4.0f}, around.lanes.track_color(track));
        const std::string name = around.lanes.track_name(track);
        canvas.text_within({K_SIDE, 24.0f}, width, name.empty() ? number : name,
                           {FontFace::Condensed, 21.0f, colors.ink});
        canvas.text_within({K_SIDE, 45.0f}, width, rig_name(around.tracks, track),
                           {FontFace::Regular, 13.0f, colors.dim});
        std::optional<Command> asked = draw_rig_row(canvas, {K_SIDE, 58.0f, width, 28.0f},
                                                    around.tracks, around.freezer, track);
        const float foot = K_SIZE.y - 40.0f;
        draw_strip(canvas, {K_SIDE, 102.0f, width, foot - 112.0f}, around, track, peak);
        if (around.tracks.track_count() > 1 &&
            text_button(canvas, "remove_track", {K_SIDE, foot, width, 28.0f}, "Remove the track",
                        std::nullopt, "Take the track, its lane and its rig away"))
        {
            asked = Command::RemoveTrack;
        }
        return asked;
    }
} // namespace ui
