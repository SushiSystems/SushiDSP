/**************************************************************************/
/* arrangement_view.cpp                                                   */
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
 * @file arrangement_view.cpp
 * @brief Implements the tracks on their timeline.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/arrangement_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include <SushiDSP/nodes/capture/transport.hpp>

#include "audio_import_cache.hpp"
#include "file_name.hpp"
#include "ui/musical_grid.hpp"
#include "ui/project_bar.hpp"
#include "ui/region.hpp"
#include "ui/scroll_bar.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the width of the headers.
        constexpr float K_HEADERS = 232.0f;

        /// @brief Holds the height of the scroll bar under the lanes with its margin.
        constexpr float K_SCROLL = 18.0f;

        /// @brief Holds the share of a view the wheel scrolls by at one notch.
        constexpr float K_WHEEL_SHARE = 0.12f;

        /// @brief Holds how far a notch moves the lanes up or down, in units.
        constexpr float K_WHEEL_DOWN = 48.0f;

        /// @brief Counts the rows of takes each lane shows.
        std::vector<std::uint32_t> open_takes(const Arrangement& arrangement,
                                              const TimelineLook& look)
        {
            std::vector<std::uint32_t> takes;
            for (std::size_t lane = 0; lane < arrangement.lanes.size(); ++lane)
            {
                const std::uint32_t count = layer_count(arrangement.lanes[lane]);
                takes.push_back(count > 1 && look.open_lanes.count(lane) != 0 ? count : 0);
            }
            return takes;
        }

        /// @brief Names the file being decoded and how many wait behind it.
        void draw_decoding(const Canvas& canvas, const Rect& rect,
                           const SushiDSP::host::AudioImportQueue& imports)
        {
            const std::string decoding = imports.decoding();
            if (decoding.empty())
            {
                return;
            }
            const std::size_t counted = imports.pending();
            std::string line = "Reading " + file_name_of(decoding);
            if (counted > 1)
            {
                line += ", " + std::to_string(counted - 1) + " waiting";
            }
            canvas.text_within({rect.x + 6.0f, rect.centre().y}, rect.w - 12.0f, line,
                               {FontFace::Condensed, 13.0f, palette().accent});
        }

        /// @brief Draws the line where the tape stands down a height.
        void draw_playhead(const Canvas& canvas, float x, Vec2 size, bool has_head)
        {
            if (x < 0.0f || x > size.x)
            {
                return;
            }
            const Color color = palette().accent;
            canvas.fill({x - 0.75f, 0.0f, 1.5f, size.y}, color);
            if (has_head)
            {
                canvas.polygon({{x - 6.0f, size.y - 11.0f}, {x + 6.0f, size.y - 11.0f},
                                {x, size.y}},
                               color);
            }
        }
    } // namespace

    void ArrangementView::lay_out(const TracksDesks& desks, float height)
    {
        drawn_.rows = lay_out_lanes(open_takes(desks.clips.arrangement(), state_.look), height);
        const float below = std::max(height_of(drawn_.rows) - height, 0.0f);
        scrolled_down_ = std::clamp(scrolled_down_, 0.0f, below);
    }

    std::string ArrangementView::place_file(const TracksDesks& desks,
                                            SushiDSP::host::AudioImportQueue& imports,
                                            const std::string& path, const LanePlace& place) const
    {
        const SushiDSP::MusicalClock& clock = desks.tape.musical_clock();
        const TimelineLook& look = state_.look;
        const std::uint64_t start =
            look.is_snapping
                ? snapped(place.frame, grid_step(look.scale, clock, look.feel), clock)
                : place.frame;
        if (SushiDSP::host::AudioImportCache::can_import(path))
        {
            imports.request(path, place.lane, start, desks.tape.sample_rate());
            return "";
        }
        std::string refusal;
        return desks.lanes.place_clip(place.lane, path, start, refusal) ? "" : refusal;
    }

    std::string ArrangementView::take_file(const TracksDesks& desks,
                                           SushiDSP::host::AudioImportQueue& imports,
                                           const std::string& path, ImVec2 screen)
    {
        const Vec2 point{(screen.x - drawn_.corner.x) / drawn_.scale,
                         (screen.y - drawn_.corner.y) / drawn_.scale};
        const bool is_inside = Rect{0.0f, 0.0f, drawn_.size.x, drawn_.size.y}.holds(point);
        const std::optional<std::size_t> lane =
            is_inside ? lane_at(drawn_.rows, point.y + scrolled_down_) : std::nullopt;
        return lane.has_value()
                   ? place_file(desks, imports, path,
                                {state_.look.scale.frame_of_x(point.x), *lane})
                   : "Drop the file on a lane.";
    }

    void ArrangementView::carry_out(Command command, const TracksDesks& desks)
    {
        ui::carry_out(command, desks, state_);
    }

    void ArrangementView::draw_headers(const Canvas& canvas, const Rect& rect,
                                       const TracksDesks& desks, const Peaks& peaks)
    {
        canvas.fill({rect.x, rect.y, rect.w, Ruler::K_HEIGHT}, palette().bar);
        std::string refusal;
        if (text_button(canvas, "add_track",
                        {rect.x + 6.0f, rect.y + 5.0f, rect.w - 12.0f, Ruler::K_HEIGHT - 10.0f},
                        "+ Add track", std::nullopt, "Add a track with an empty rig") &&
            !desks.tracks.add_track(refusal))
        {
            desks.notice.say(refusal, Notice::Tone::Refused);
        }
        const Rect under{rect.x, rect.y + Ruler::K_HEIGHT, rect.w, rect.h - Ruler::K_HEIGHT};
        const Region region(canvas, "headers", under);
        const Canvas inside = region.canvas().moved({0.0f, -scrolled_down_});
        const Arrangement& arrangement = desks.clips.arrangement();
        const std::size_t count = std::min(drawn_.rows.size(), desks.tracks.track_count());
        for (std::size_t track = 0; track < count; ++track)
        {
            const LaneRow& row = drawn_.rows[track];
            const TrackHeaders::Takes takes{layer_count(arrangement.lanes[track]), row.takes > 0};
            if (headers_.draw(inside, {2.0f, row.top, rect.w - 4.0f, row.clip_height},
                              {desks.tracks, desks.lanes, desks.freezer}, track, peaks[track],
                              takes))
            {
                if (state_.look.open_lanes.erase(track) == 0)
                {
                    state_.look.open_lanes.insert(track);
                }
            }
            TrackHeaders::draw_takes(inside, rect.w, row, desks.clips, track);
        }
    }

    void ArrangementView::work_wheel(const Canvas& canvas, const Rect& rect)
    {
        const ImGuiIO& io = ImGui::GetIO();
        const Vec2 point = canvas.from_screen(io.MousePos);
        if (!ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows |
                                    ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) ||
            !rect.holds(point))
        {
            return;
        }
        TimelineScale& scale = state_.look.scale;
        if (ImGui::IsMouseDragging(ImGuiMouseButton_Middle, 0.0f))
        {
            scroll_by(scale, -io.MouseDelta.x / canvas.scale());
            scrolled_down_ -= io.MouseDelta.y / canvas.scale();
        }
        scroll_by(scale, -io.MouseWheelH * rect.w * K_WHEEL_SHARE);
        if (io.MouseWheel == 0.0f)
        {
            return;
        }
        if (io.KeyCtrl)
        {
            zoom_about(scale, point.x - rect.x,
                       std::pow(K_ZOOM_STEP, static_cast<double>(io.MouseWheel)));
        }
        else if (io.KeyShift)
        {
            scrolled_down_ -= io.MouseWheel * K_WHEEL_DOWN;
        }
        else
        {
            scroll_by(scale, -io.MouseWheel * rect.w * K_WHEEL_SHARE);
        }
    }

    void ArrangementView::draw_timeline(const Canvas& canvas, const Rect& rect,
                                        const TracksDesks& desks,
                                        SushiDSP::host::AudioImportQueue& imports)
    {
        TimelineLook& look = state_.look;
        state_.lanes_width = rect.w;
        const SushiDSP::Transport& transport = desks.tape.transport();
        const bool is_held = ImGui::IsMouseDown(ImGuiMouseButton_Left);
        if (look.is_following && !is_held &&
            transport.state() != SushiDSP::TransportState::Stopped)
        {
            bring_into_view(look.scale, transport.position_frames(), rect.w);
        }
        {
            const Region region(canvas, "ruler", {rect.x, rect.y, rect.w, Ruler::K_HEIGHT});
            ruler_.draw(region.canvas(), rect.w, desks.tape, look);
            draw_playhead(region.canvas(), look.scale.x_of(transport.position_frames()),
                          {rect.w, Ruler::K_HEIGHT}, true);
        }
        const Rect view{rect.x, rect.y + Ruler::K_HEIGHT, rect.w,
                        rect.h - Ruler::K_HEIGHT - K_SCROLL};
        drawn_.corner = canvas.at({view.x, view.y});
        drawn_.size = {view.w, view.h};
        drawn_.scale = canvas.scale();
        std::optional<LaneCanvas::DroppedFile> dropped;
        {
            const Region region(canvas, "lanes", view);
            const Canvas inside = region.canvas().moved({0.0f, -scrolled_down_});
            dropped = lanes_.draw(
                inside, {view.w, view.h + scrolled_down_}, drawn_.rows, look,
                {desks.tracks, desks.lanes, desks.clips, desks.tape, desks.takes, state_.editor});
            draw_playhead(region.canvas(), look.scale.x_of(transport.position_frames()),
                          {view.w, view.h}, false);
        }
        draw_scroll_bar(canvas, {rect.x, rect.y + rect.h - K_SCROLL + 3.0f, rect.w, 13.0f},
                        look.scale, arrangement_end(desks.clips.arrangement()));
        work_wheel(canvas, {rect.x, rect.y, rect.w, rect.h - K_SCROLL});
        if (dropped.has_value())
        {
            desks.notice.say(place_file(desks, imports, dropped->path, dropped->place),
                             Notice::Tone::Refused);
        }
    }

    void ArrangementView::draw_removal(const TracksDesks& desks)
    {
        // Removing a track asks about its files every time; see applications/host_gui/ui/README.md.
        if (removal_.has_value() && !ImGui::IsPopupOpen("Remove track"))
        {
            ImGui::OpenPopup("Remove track");
        }
        if (!ImGui::BeginPopupModal("Remove track", nullptr,
                                    ImGuiWindowFlags_AlwaysAutoResize |
                                        ImGuiWindowFlags_NoSavedSettings))
        {
            return;
        }
        ImGui::TextUnformatted("Remove the lane, or the lane and the files it reads?");
        ImGui::Spacing();
        const bool lane_only = ImGui::Button("Lane only");
        ImGui::SameLine();
        const bool lane_and_files = ImGui::Button("Lane and files");
        ImGui::SameLine();
        const bool is_cancelled =
            ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape);
        std::string refusal;
        if ((lane_only || lane_and_files) && removal_.has_value())
        {
            state_.look.open_lanes.clear();
            if (!desks.tracks.remove_track(*removal_, lane_and_files, refusal))
            {
                desks.notice.say(refusal, Notice::Tone::Refused);
            }
        }
        if (lane_only || lane_and_files || is_cancelled)
        {
            removal_.reset();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    void ArrangementView::draw(const Canvas& canvas, Vec2 size, const TracksDesks& desks,
                               SushiDSP::host::AudioImportQueue& imports)
    {
        canvas.fill({0.0f, 0.0f, size.x, size.y}, palette().background);
        const std::optional<Command> asked =
            draw_project_bar(canvas, size.x, desks.project, desks.clips, state_);
        if (asked.has_value())
        {
            carry_out(*asked, desks);
        }

        Peaks peaks{};
        for (std::size_t track = 0; track < desks.tracks.track_count(); ++track)
        {
            peaks[track] = desks.tracks.take_track_peak(track);
        }
        const float top = K_PROJECT_BAR_HEIGHT;
        const float height = size.y - top;
        {
            const Region region(canvas, "inspector", {0.0f, top, TrackInspector::K_WIDTH, height});
            const std::optional<std::size_t> removed = inspector_.draw(
                region.canvas(), {TrackInspector::K_WIDTH, height},
                {desks.tracks, desks.lanes, desks.clips, desks.freezer, state_.editor,
                 desks.tape.sample_rate(), desks.notice, desks.page},
                peaks[desks.tracks.selected()]);
            removal_ = removed.has_value() ? removed : removal_;
        }

        lay_out(desks, height - Ruler::K_HEIGHT - K_SCROLL);
        const float left = TrackInspector::K_WIDTH + K_HEADERS;
        const float right = state_.has_master ? MasterPanel::K_WIDTH : 0.0f;
        const Rect headers{TrackInspector::K_WIDTH, top, K_HEADERS, height - K_SCROLL};
        draw_headers(canvas, headers, desks, peaks);
        draw_decoding(canvas, {headers.x, size.y - K_SCROLL, headers.w, K_SCROLL}, imports);
        draw_timeline(canvas, {left, top, size.x - left - right, height}, desks, imports);
        if (state_.has_master)
        {
            const Region region(canvas, "master", {size.x - right, top, right, height});
            master_.draw(region.canvas(), {right, height}, desks.master);
        }
        draw_removal(desks);

        if (const std::optional<std::string> chosen = state_.import.draw())
        {
            const std::uint64_t playhead = desks.tape.transport().position_frames();
            desks.notice.say(
                place_file(desks, imports, *chosen, {playhead, desks.tracks.selected()}),
                Notice::Tone::Refused);
        }
    }
} // namespace ui
