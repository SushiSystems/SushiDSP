/**************************************************************************/
/* track_headers.cpp                                                      */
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
 * @file track_headers.cpp
 * @brief Implements the headers left of the lanes.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/track_headers.hpp"

#include <cstdint>
#include <string>

#include <imgui.h>

#include "arrangement_edits.hpp"
#include "ui/field_frame.hpp"
#include "ui/strip_controls.hpp"
#include "ui/text_field.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    bool TrackHeaders::draw(const Canvas& canvas, const Rect& rect, const Surroundings& around,
                            std::size_t track, float peak, const Takes& takes)
    {
        const Palette& colors = palette();
        ImGui::PushID(static_cast<int>(track));
        const bool is_selected = around.tracks.selected() == track;
        // The controls on the header lie over the area that selects it.
        ImGui::SetNextItemAllowOverlap();
        if (press_area(canvas, "header", rect).clicked)
        {
            around.tracks.select(track);
        }
        canvas.fill(rect, is_selected ? colors.button : colors.panel, 4.0f);
        if (is_selected)
        {
            canvas.outline(rect, colors.first_cable, 4.0f);
        }

        const Rect number{rect.x + 4.0f, rect.y + 5.0f, 26.0f, 26.0f};
        const Press color = press_area(canvas, "number", number);
        tip("The track's colour");
        canvas.fill(number, around.lanes.track_color(track), 4.0f);
        canvas.text(number.centre(), std::to_string(track + 1),
                    {FontFace::Condensed, 16.0f, palette_of(ThemeKind::Urushi).background,
                     Align::Centre});
        if (color.clicked)
        {
            ImGui::OpenPopup("colors");
        }
        draw_color_menu(canvas, number, around.lanes, track);

        const float right = rect.x + rect.w - 15.0f;
        const bool has_takes = takes.count > 1;
        {
            const float left = number.x + number.w + 6.0f;
            const FieldFrame frame(canvas,
                                   {left, rect.y + 5.0f, right - left - (has_takes ? 38.0f : 4.0f),
                                    26.0f});
            if (TextField("##name", names_[track].data(), K_NAME_CAPACITY,
                          around.lanes.track_name(track), "Track " + std::to_string(track + 1)))
            {
                around.lanes.set_track_name(track, names_[track].data());
            }
        }
        bool asked = false;
        if (has_takes)
        {
            asked = text_button(canvas, "takes", {right - 34.0f, rect.y + 5.0f, 32.0f, 26.0f},
                                (takes.is_open ? "-" : "+") + std::to_string(takes.count),
                                takes.is_open ? std::optional<Color>(colors.first_cable)
                                              : std::nullopt,
                                takes.is_open ? "Hide the takes" : "Show the takes of this lane");
        }

        const float row = rect.y + 38.0f;
        draw_track_switches(canvas, {rect.x + 4.0f, row, 84.0f, 24.0f}, around.tracks, around.lanes,
                            track);
        TrackStrip strip = around.tracks.strip(track);
        if (slider(canvas, "level", {rect.x + 96.0f, row + 3.0f, right - rect.x - 104.0f, 18.0f},
                   false, K_TRACK_LEVEL, strip.level_db))
        {
            around.tracks.set_strip(track, strip);
        }
        if (around.freezer.freeze_state(track) != FreezeState::Live && rect.h > 84.0f)
        {
            const bool is_frozen = around.freezer.freeze_state(track) == FreezeState::Frozen;
            canvas.text({rect.x + 6.0f, rect.y + rect.h - 12.0f}, is_frozen ? "Frozen" : "Freezing",
                        {FontFace::Condensed, 13.0f, colors.first_cable});
        }
        level_meter(canvas, {right + 4.0f, rect.y + 5.0f, 6.0f, rect.h - 10.0f},
                    levels_[track].update(peak));
        ImGui::PopID();
        return asked;
    }

    void TrackHeaders::draw_takes(const Canvas& canvas, float width, const LaneRow& row,
                                  ArrangementDesk& clips, std::size_t track)
    {
        ImGui::PushID(static_cast<int>(track));
        for (std::uint32_t layer = 0; layer < row.takes; ++layer)
        {
            ImGui::PushID(static_cast<int>(layer));
            const Rect button{36.0f, take_top(row, layer) + 4.0f, width - 40.0f,
                              K_TAKE_HEIGHT - 8.0f};
            if (text_button(canvas, "take", button, "Take " + std::to_string(layer + 1),
                            std::nullopt,
                            "Hear this take throughout. Drag along it to hear a part of it"))
            {
                clips.commit(with_choice(clips.arrangement(), track,
                                         {0, arrangement_end(clips.arrangement()), layer}));
            }
            ImGui::PopID();
        }
        ImGui::PopID();
    }
} // namespace ui
