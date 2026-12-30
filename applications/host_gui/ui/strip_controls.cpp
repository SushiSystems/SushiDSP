/**************************************************************************/
/* strip_controls.cpp                                                     */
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
 * @file strip_controls.cpp
 * @brief Implements the controls of a track's strip, wherever they are drawn.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/strip_controls.hpp"

#include <imgui.h>

#include "track_palette.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    const SushiDSP::ParameterDescriptor K_TRACK_LEVEL = {
        "track_level", "Level", -60.0f, 12.0f, 0.0f, SushiDSP::ParamKind::Decibel, "dB"};

    const SushiDSP::ParameterDescriptor K_TRACK_PAN = {
        "track_pan", "Pan", -1.0f, 1.0f, 0.0f, SushiDSP::ParamKind::Linear, ""};

    void draw_track_switches(const Canvas& canvas, const Rect& rect, TrackList& tracks,
                             ClipLanes& lanes, std::size_t track)
    {
        constexpr float K_GAP = 3.0f;
        const Palette& colors = palette();
        const float width = (rect.w - 2.0f * K_GAP) / 3.0f;
        const auto lit = [](bool is_on, Color color)
        {
            return is_on ? std::optional<Color>(color) : std::nullopt;
        };
        const bool is_armed = lanes.record_track() == track;
        if (text_button(canvas, "record_here", {rect.x, rect.y, width, rect.h}, "R",
                        lit(is_armed, colors.refusal), "Record onto this track"))
        {
            toggle_record_track(tracks, lanes, track);
        }
        TrackStrip strip = tracks.strip(track);
        const float mute = rect.x + width + K_GAP;
        if (text_button(canvas, "mute", {mute, rect.y, width, rect.h}, "M",
                        lit(strip.muted, colors.notice), "Mute this track"))
        {
            strip.muted = !strip.muted;
            tracks.set_strip(track, strip);
        }
        if (text_button(canvas, "solo", {mute + width + K_GAP, rect.y, width, rect.h}, "S",
                        lit(strip.soloed, colors.first_cable), "Hear only this track"))
        {
            strip.soloed = !strip.soloed;
            tracks.set_strip(track, strip);
        }
    }

    void toggle_record_track(TrackList& tracks, ClipLanes& lanes, std::size_t track)
    {
        const bool is_armed = lanes.record_track() == track;
        lanes.set_record_track(is_armed ? std::nullopt : std::optional<std::size_t>(track));
        // What is played is heard through the rig of the track it is recorded onto.
        if (!is_armed)
        {
            tracks.select(track);
        }
    }

    std::optional<Command> draw_rig_row(const Canvas& canvas, const Rect& rect,
                                        const TrackList& tracks, const FreezeDesk& freezer,
                                        std::size_t track)
    {
        constexpr float K_GAP = 4.0f;
        const Palette& colors = palette();
        const float width = (rect.w - 2.0f * K_GAP) / 3.0f;
        const auto place = [&rect, width](float index)
        {
            return Rect{rect.x + index * (width + K_GAP), rect.y, width, rect.h};
        };
        std::optional<Command> asked;
        if (text_button(canvas, "open_rig", place(0.0f), "Open rig", std::nullopt,
                        "Go to the gear this track plays through"))
        {
            asked = Command::OpenRig;
        }
        const bool is_bypassed = tracks.strip(track).rig_bypassed;
        if (text_button(canvas, "rig_switch", place(1.0f), is_bypassed ? "Rig off" : "Rig on",
                        is_bypassed ? std::nullopt : std::optional<Color>(colors.first_cable),
                        is_bypassed ? "Switch the rig on"
                                    : "Switch the rig off: the track plays without it, and it "
                                      "costs nothing"))
        {
            asked = Command::RigSwitch;
        }
        const Rect freeze = place(2.0f);
        const FreezeState state = freezer.freeze_state(track);
        if (state == FreezeState::Rendering)
        {
            canvas.fill(freeze, colors.well, 4.0f);
            canvas.fill({freeze.x, freeze.y, freeze.w * freezer.freeze_progress(), freeze.h},
                        with_opacity(colors.first_cable, 0.5f), 4.0f);
            canvas.text(freeze.centre(), "Freezing",
                        {FontFace::Condensed, 14.0f, colors.ink, Align::Centre});
            return asked;
        }
        const bool is_frozen = state == FreezeState::Frozen;
        if (text_button(canvas, "freeze", freeze, is_frozen ? "Thaw" : "Freeze",
                        is_frozen ? std::optional<Color>(colors.first_cable) : std::nullopt,
                        is_frozen ? "Run the clips through the rig again"
                                  : "Render the rig into a file, so the clips cost no rig"))
        {
            asked = Command::Freeze;
        }
        return asked;
    }

    void draw_color_swatches(ClipLanes& lanes, std::size_t track)
    {
        const float side = 1.3f * ImGui::GetFontSize();
        for (std::size_t entry = 0; entry < track_palette_size(); ++entry)
        {
            if (entry != 0)
            {
                ImGui::SameLine(0.0f, 4.0f);
            }
            ImGui::PushID(static_cast<int>(entry));
            if (ImGui::ColorButton("color", to_imvec4(track_palette_color(entry)),
                                   ImGuiColorEditFlags_NoTooltip, ImVec2(side, side)))
            {
                lanes.set_track_color(track, track_palette_color(entry));
                ImGui::CloseCurrentPopup();
            }
            ImGui::PopID();
        }
    }

    void draw_color_menu(const Canvas& canvas, const Rect& rect, ClipLanes& lanes,
                         std::size_t track)
    {
        place_popup(canvas, rect, PopupSide::Under);
        if (ImGui::BeginPopup("colors"))
        {
            draw_color_swatches(lanes, track);
            ImGui::EndPopup();
        }
    }
} // namespace ui
