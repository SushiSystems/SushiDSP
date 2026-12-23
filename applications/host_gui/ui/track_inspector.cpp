/**************************************************************************/
/* track_inspector.cpp                                                    */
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
 * @file track_inspector.cpp
 * @brief Implements the panel of the selected track and the selected clips.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/track_inspector.hpp"

#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>

#include <imgui.h>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

#include "arrangement_edits.hpp"
#include "ui/clip_painter.hpp"
#include "ui/knob_math.hpp"
#include "ui/strip_controls.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the space left and right of what the panel shows.
        constexpr float K_SIDE = 14.0f;

        /// @brief Holds the height of the part under the strip that shows the selected clips.
        constexpr float K_CLIPS = 176.0f;

        /// @brief Describes a clip's level and the length of a fade.
        constexpr SushiDSP::ParameterDescriptor K_CLIP_LEVEL = {
            "clip_level", "Level", -36.0f, 12.0f, 0.0f, SushiDSP::ParamKind::Decibel, "dB"};
        constexpr SushiDSP::ParameterDescriptor K_CLIP_FADE = {
            "clip_fade", "Fade", 0.0f, 5000.0f, 0.0f, SushiDSP::ParamKind::Linear, "ms"};

        /// @brief Lists the levels marked beside the fader, in decibels.
        constexpr float K_MARKS[] = {12.0f, 0.0f, -12.0f, -24.0f, -40.0f, -60.0f};

        /// @brief Names a track's rig after its preset.
        std::string rig_name(const TrackList& tracks, std::size_t track)
        {
            const std::string stem =
                std::filesystem::u8path(tracks.preset_path(track)).stem().u8string();
            return stem.empty() ? "Rig without a preset" : stem;
        }

        /// @brief Writes a balance as it is read from the listener's side.
        std::string pan_text(float pan)
        {
            const int percent = static_cast<int>((pan < 0.0f ? -pan : pan) * 100.0f + 0.5f);
            return percent == 0 ? "C" : std::to_string(percent) + (pan < 0.0f ? " L" : " R");
        }
    } // namespace

    void TrackInspector::draw_rig(const Canvas& canvas, const Surroundings& around,
                                  std::size_t track)
    {
        const Palette& colors = palette();
        const float width = K_WIDTH - 2.0f * K_SIDE;
        const std::string name = around.lanes.track_name(track);
        canvas.fill({0.0f, 0.0f, K_WIDTH, 4.0f}, around.lanes.track_color(track));
        canvas.text_within({K_SIDE, 26.0f}, width,
                           name.empty() ? "Track " + std::to_string(track + 1) : name,
                           {FontFace::Condensed, 21.0f, colors.ink});
        canvas.text_within({K_SIDE, 47.0f}, width, rig_name(around.tracks, track),
                           {FontFace::Regular, 13.0f, colors.dim});
        if (text_button(canvas, "open_rig", {K_SIDE, 60.0f, 104.0f, 28.0f}, "Open the rig",
                        std::nullopt, "Go to the gear this track plays through"))
        {
            around.page = Page::Gear;
        }
        TrackStrip strip = around.tracks.strip(track);
        if (text_button(canvas, "rig_switch", {K_SIDE + 110.0f, 60.0f, width - 110.0f, 28.0f},
                        strip.rig_bypassed ? "Rig off" : "Rig on",
                        strip.rig_bypassed ? std::nullopt
                                           : std::optional<Color>(colors.first_cable),
                        "Run the track through its rig, or past it"))
        {
            strip.rig_bypassed = !strip.rig_bypassed;
            around.tracks.set_strip(track, strip);
        }

        const Rect freeze{K_SIDE, 94.0f, width, 28.0f};
        const FreezeState state = around.freezer.freeze_state(track);
        if (state == FreezeState::Rendering)
        {
            canvas.fill(freeze, colors.well, 4.0f);
            canvas.fill({freeze.x, freeze.y, freeze.w * around.freezer.freeze_progress(), freeze.h},
                        with_opacity(colors.first_cable, 0.5f), 4.0f);
            canvas.text(freeze.centre(), "Freezing",
                        {FontFace::Condensed, 15.0f, colors.ink, Align::Centre});
            return;
        }
        const bool is_frozen = state == FreezeState::Frozen;
        if (!text_button(canvas, "freeze", freeze, is_frozen ? "Thaw" : "Freeze",
                         is_frozen ? std::optional<Color>(colors.first_cable) : std::nullopt,
                         is_frozen ? "Run the clips through the rig again"
                                   : "Render the rig into a file, so the clips cost no rig"))
        {
            return;
        }
        std::string refusal;
        if (is_frozen)
        {
            around.freezer.thaw(track);
        }
        else if (!around.freezer.freeze(track, refusal))
        {
            around.notice.say(refusal, Notice::Tone::Refused);
        }
    }

    void TrackInspector::draw_strip(const Canvas& canvas, const Rect& rect,
                                    const Surroundings& around, std::size_t track, float peak)
    {
        const Palette& colors = palette();
        TrackStrip strip = around.tracks.strip(track);
        const Vec2 pan{rect.x + 26.0f, rect.y + 44.0f};
        canvas.text({pan.x, rect.y + 6.0f}, "Pan",
                    {FontFace::Condensed, 14.0f, colors.dim, Align::Centre});
        bool changed = knob(canvas, "pan", pan, 20.0f, panel_knob_skin(), K_TRACK_PAN, strip.pan);
        canvas.text({pan.x, pan.y + 36.0f}, pan_text(strip.pan),
                    {FontFace::Regular, 13.0f, colors.ink, Align::Centre});

        const float middle = rect.x + 0.66f * rect.w;
        const Rect way{middle - 17.0f, rect.y, 34.0f, rect.h - 58.0f};
        for (const float mark : K_MARKS)
        {
            const float y = fader_y(way, value_to_normalized(K_TRACK_LEVEL, mark));
            char text[8];
            std::snprintf(text, sizeof(text), "%+.0f", mark);
            canvas.text({middle - 24.0f, y}, mark == 0.0f ? "0" : text,
                        {FontFace::Regular, 11.5f, colors.dim, Align::Right});
        }
        changed = fader(canvas, "level", way, around.lanes.track_color(track),
                        with_opacity(colors.edge, 0.0f), K_TRACK_LEVEL, strip.level_db) ||
                  changed;
        level_meter(canvas, {middle + 28.0f, way.y, 8.0f, way.h}, level_.update(peak));
        canvas.text({middle, rect.y + rect.h - 44.0f}, value_text(K_TRACK_LEVEL, strip.level_db),
                    {FontFace::SemiBold, 14.0f, colors.ink, Align::Centre});
        if (changed)
        {
            around.tracks.set_strip(track, strip);
        }
        draw_track_switches(canvas, {rect.x, rect.y + rect.h - 28.0f, rect.w, 28.0f},
                            around.tracks, around.lanes, track);
    }

    void TrackInspector::draw_clips(const Canvas& canvas, const Rect& rect,
                                    const Surroundings& around)
    {
        const Palette& colors = palette();
        const Arrangement& now = around.desk.arrangement();
        const ClipSelection& selection = around.editor.selection();
        canvas.fill({rect.x, rect.y, rect.w, 1.0f}, colors.edge);
        const std::optional<ClipAddress> address =
            selection.empty() ? std::nullopt : address_of(now, *selection.begin());
        if (!address.has_value())
        {
            canvas.text({rect.x, rect.y + 20.0f}, "Click a clip for its level",
                        {FontFace::Regular, 13.0f, colors.dim});
            held_ = {};
            return;
        }
        const ClipPlacement& clip = now.lanes[address->lane].clips[address->index];
        canvas.text_within({rect.x, rect.y + 18.0f}, rect.w,
                           selection.size() == 1 ? clip_name(clip)
                                                 : std::to_string(selection.size()) + " clips",
                           {FontFace::Condensed, 17.0f, colors.ink});

        const auto milliseconds = [&around](std::uint64_t frames)
        {
            return static_cast<float>(1000.0 * static_cast<double>(frames) / around.sample_rate);
        };
        struct Row
        {
                const char* id;
                const char* label;
                const SushiDSP::ParameterDescriptor& param;
                float value;
        };
        const Row rows[] = {
            {"clip_level", "Level", K_CLIP_LEVEL, clip.level_db},
            {"clip_fade_in", "Fade in", K_CLIP_FADE, milliseconds(clip.fade_in_frames)},
            {"clip_fade_out", "Fade out", K_CLIP_FADE, milliseconds(clip.fade_out_frames)}};
        for (int index = 0; index < 3; ++index)
        {
            const Row& row = rows[index];
            const float top = rect.y + 36.0f + 45.0f * static_cast<float>(index);
            float value = held_.row == index ? held_.value : row.value;
            if (slider(canvas, row.id, {rect.x, top + 16.0f, rect.w, 18.0f}, false, row.param,
                       value))
            {
                held_ = {index, value};
            }
            char reading[24];
            std::snprintf(reading, sizeof(reading), index == 0 ? "%+.1f dB" : "%.0f ms",
                          static_cast<double>(value));
            canvas.text({rect.x, top + 6.0f}, row.label, {FontFace::Regular, 13.0f, colors.dim});
            canvas.text({rect.x + rect.w, top + 6.0f}, reading,
                        {FontFace::Regular, 13.0f, colors.ink, Align::Right});
        }

        // A drag is one step of undo, so the clips change when the pointer lets go.
        if (held_.row < 0 || ImGui::IsMouseDown(ImGuiMouseButton_Left))
        {
            return;
        }
        const Held held = std::exchange(held_, {});
        if (held.row == 0)
        {
            around.desk.commit(with_level(now, selection, held.value));
            return;
        }
        const auto frames = static_cast<std::uint64_t>(static_cast<double>(held.value) *
                                                       around.sample_rate / 1000.0);
        Arrangement next = now;
        for (const std::uint64_t id : selection)
        {
            next = with_fade(next, id, held.row == 1 ? ClipEdge::Begin : ClipEdge::End, frames);
        }
        around.desk.commit(std::move(next));
    }

    std::optional<std::size_t> TrackInspector::draw(const Canvas& canvas, Vec2 size,
                                                    const Surroundings& around, float peak)
    {
        const Palette& colors = palette();
        canvas.fill({0.0f, 0.0f, size.x, size.y}, colors.panel);
        const std::size_t track = around.tracks.selected();
        ImGui::PushID("inspector");
        draw_rig(canvas, around, track);
        const float width = K_WIDTH - 2.0f * K_SIDE;
        const float bottom = size.y - 42.0f;
        draw_strip(canvas, {K_SIDE, 140.0f, width, bottom - K_CLIPS - 152.0f}, around, track,
                   peak);
        draw_clips(canvas, {K_SIDE, bottom - K_CLIPS, width, K_CLIPS}, around);
        const bool asked = around.tracks.track_count() > 1 &&
                           text_button(canvas, "remove_track", {K_SIDE, size.y - 38.0f, width, 28.0f},
                                       "Remove the track", std::nullopt,
                                       "Take the track, its lane and its rig away");
        ImGui::PopID();
        return asked ? std::optional<std::size_t>(track) : std::nullopt;
    }
} // namespace ui
