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

#include <optional>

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
        const float width = (rect.w - 3.0f * K_GAP) / 4.0f;
        const auto lit = [](bool is_on, Color color)
        {
            return is_on ? std::optional<Color>(color) : std::nullopt;
        };
        const bool is_armed = lanes.record_track() == track;
        if (text_button(canvas, "record_here", {rect.x, rect.y, width, rect.h}, "R",
                        lit(is_armed, colors.refusal), "Record onto this track"))
        {
            lanes.set_record_track(is_armed ? std::nullopt : std::optional<std::size_t>(track));
            // What is played is heard through the rig of the track it is recorded onto.
            if (!is_armed)
            {
                tracks.select(track);
            }
        }
        TrackStrip strip = tracks.strip(track);
        const float power = rect.x + width + K_GAP;
        if (power_button(canvas, {power, rect.y, width, rect.h}, !strip.switched_off,
                         "this track"))
        {
            strip.switched_off = !strip.switched_off;
            tracks.set_strip(track, strip);
        }
        const float mute = power + width + K_GAP;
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

    void draw_color_menu(const Canvas& canvas, const Rect& rect, ClipLanes& lanes,
                         std::size_t track)
    {
        place_popup(canvas, rect, PopupSide::Under);
        if (!ImGui::BeginPopup("colors"))
        {
            return;
        }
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
        ImGui::EndPopup();
    }
} // namespace ui
