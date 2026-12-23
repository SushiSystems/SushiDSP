/**************************************************************************/
/* lane_canvas.cpp                                                        */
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
 * @file lane_canvas.cpp
 * @brief Implements the lanes with their clips and what the pointer does there.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/lane_canvas.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include <imgui.h>

#include "arrangement_edits.hpp"
#include "lane_composition.hpp"
#include "ui/clip_painter.hpp"
#include "ui/musical_grid.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds how far the pointer goes before a press counts as a drag.
        constexpr float K_DRAG_START = 3.0f;

        /// @brief Returns the rectangle between two corners.
        Rect rect_between(Vec2 one, Vec2 other)
        {
            return {std::min(one.x, other.x), std::min(one.y, other.y), std::fabs(one.x - other.x),
                    std::fabs(one.y - other.y)};
        }

        /// @brief Reports whether two rectangles touch.
        bool touch(const Rect& one, const Rect& other)
        {
            return one.x <= other.x + other.w && other.x <= one.x + one.w &&
                   one.y <= other.y + other.h && other.y <= one.y + one.h;
        }

        /// @brief Draws the lines of the grid down the lanes.
        void draw_grid(const Canvas& canvas, Vec2 size, const TimelineLook& look,
                       const SushiDSP::MusicalClock& clock)
        {
            const Color ink = palette().ink;
            for (const GridLine& line :
                 grid_lines(look.scale, clock, grid_step(look.scale, clock, look.feel), size.x))
            {
                const float opacity = line.mark == GridMark::Bar    ? 0.2f
                                      : line.mark == GridMark::Beat ? 0.09f
                                                                    : 0.045f;
                canvas.fill({line.x, 0.0f, 1.0f, size.y}, with_opacity(ink, opacity));
            }
        }

        /// @brief Draws the clips of a lane and, when it is open, its takes.
        void draw_lane(const Canvas& canvas, float width, const LaneState& lane,
                       const LaneRow& row, const TimelineScale& scale, Color color,
                       const LaneCanvas::Surroundings& around)
        {
            const Vec2 visible{0.0f, width};
            const auto look_of = [&](const ClipPlacement& clip)
            {
                ClipLook look;
                look.color = color;
                look.is_selected = around.editor.selection().count(clip.id) != 0;
                look.take = around.desk.take(clip.path);
                return look;
            };
            const std::vector<ClipBox> heard = heard_boxes(lane, row, scale);
            for (const ClipBox& box : heard)
            {
                const ClipPlacement& clip = lane.clips[box.clip];
                draw_clip(canvas, clip, box, visible, scale, look_of(clip));
            }
            if (row.takes == 0)
            {
                return;
            }
            for (std::uint32_t layer = 0; layer < row.takes; ++layer)
            {
                canvas.fill({0.0f, take_top(row, layer), width, 1.0f}, palette().edge);
            }
            for (const ClipBox& box : take_boxes(lane, row, scale))
            {
                const ClipPlacement& clip = lane.clips[box.clip];
                ClipLook look = look_of(clip);
                look.is_heard = false;
                draw_clip(canvas, clip, box, visible, scale, look);
                look.is_heard = true;
                look.is_selected = false;
                for (const ClipBox& stretch : heard)
                {
                    if (stretch.clip == box.clip)
                    {
                        ClipBox lit = stretch;
                        lit.rect.y = box.rect.y;
                        lit.rect.h = box.rect.h;
                        lit.has_begin = false;
                        lit.has_end = false;
                        draw_clip(canvas, clip, lit, visible, scale, look);
                    }
                }
            }
        }

        /// @brief Draws the take being recorded over its lane.
        void draw_live_take(const Canvas& canvas, float width, const LiveTake& live,
                            const LaneRow& row, const TimelineScale& scale)
        {
            const Palette& colors = palette();
            for (const ClipPlacement& pass : live.passes)
            {
                const float left = scale.x_of(pass.start_frame);
                const Rect rect{left, row.top + K_CLIP_MARGIN,
                                std::max(scale.x_of(clip_end(pass)) - left, 2.0f),
                                row.clip_height - 2.0f * K_CLIP_MARGIN};
                canvas.fill(rect, mix(colors.well, colors.refusal, 0.45f), 4.0f);
                if (live.peaks != nullptr)
                {
                    draw_wave(canvas, rect, {0.0f, width},
                              {*live.peaks, pass.take_offset, 1.0 / scale.pixels_per_frame(), 1.0f},
                              mix(colors.refusal, colors.ink, 0.45f));
                }
                canvas.outline(rect, colors.refusal, 4.0f);
            }
        }

        /// @brief Takes the file a list's row was dragged from when it is let go over an item.
        /// @return The file, or "".
        std::string dropped_file()
        {
            std::string path;
            if (ImGui::BeginDragDropTarget())
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("TAKE_FILE_PATH"))
                {
                    path = static_cast<const char*>(payload->Data);
                }
                ImGui::EndDragDropTarget();
            }
            return path;
        }

        /// @brief Shows by the pointer's shape what it would take hold of.
        void shape_pointer(ClipGrip grip)
        {
            switch (grip)
            {
            case ClipGrip::Begin:
            case ClipGrip::End:
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
                return;
            case ClipGrip::FadeIn:
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNESW);
                return;
            case ClipGrip::FadeOut:
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNWSE);
                return;
            case ClipGrip::Body:
                return;
            }
        }
    } // namespace

    LaneCanvas::Target LaneCanvas::target_at(const Arrangement& arrangement,
                                             const std::vector<LaneRow>& rows,
                                             const TimelineScale& scale, Vec2 point)
    {
        Target target;
        target.lane = lane_at(rows, point.y);
        if (!target.lane.has_value())
        {
            return target;
        }
        const LaneRow& row = rows[*target.lane];
        const LaneState& lane = arrangement.lanes[*target.lane];
        target.take = take_at(row, point.y);
        const std::optional<ClipBox> box = box_at(target.take.has_value()
                                                      ? take_boxes(lane, row, scale)
                                                      : heard_boxes(lane, row, scale),
                                                  point);
        if (!box.has_value())
        {
            return target;
        }
        const ClipPlacement& clip = lane.clips[box->clip];
        target.clip = clip.id;
        const auto units = [&scale](std::uint64_t frames)
        {
            return static_cast<float>(static_cast<double>(frames) * scale.pixels_per_frame());
        };
        const ClipGrip grip =
            grip_at(box->rect, units(clip.fade_in_frames), units(clip.fade_out_frames), point);
        const bool at_begin = grip == ClipGrip::Begin || grip == ClipGrip::FadeIn;
        const bool at_end = grip == ClipGrip::End || grip == ClipGrip::FadeOut;
        // Where another take cuts a clip off there is no edge of the clip to hold.
        if (!target.take.has_value() && !(at_begin && !box->has_begin) &&
            !(at_end && !box->has_end))
        {
            target.grip = grip;
        }
        return target;
    }

    void LaneCanvas::take_hold(const Target& target, Vec2 point, const LanePlace& place,
                               const Surroundings& around)
    {
        Drag drag;
        drag.from = point;
        drag.place = place;
        drag.take = target.take;
        const bool adds = ImGui::GetIO().KeyShift;
        if (target.clip.has_value())
        {
            if (adds)
            {
                around.editor.toggle(*target.clip);
            }
            else if (around.editor.selection().count(*target.clip) == 0)
            {
                around.editor.select({*target.clip});
            }
            if (!target.take.has_value())
            {
                drag.clip.emplace(*target.clip, target.grip, place);
            }
        }
        else if (!adds)
        {
            around.editor.select({});
        }
        drag.kept = around.editor.selection();
        if (target.lane.has_value())
        {
            around.tracks.select(*target.lane);
        }
        drag_ = std::move(drag);
    }

    std::optional<Arrangement> LaneCanvas::edited(const LanePlace& place, const TimelineLook& look,
                                                  const Surroundings& around) const
    {
        if (!drag_.has_value() || !drag_->has_moved)
        {
            return std::nullopt;
        }
        const Arrangement& now = around.desk.arrangement();
        const SushiDSP::MusicalClock& clock = around.tape.musical_clock();
        const bool snaps = look.is_snapping && !ImGui::GetIO().KeyAlt;
        const GridStep step = grid_step(look.scale, clock, look.feel);
        const auto snap = [&](std::uint64_t frame)
        {
            return snaps ? snapped(frame, step, clock) : frame;
        };
        if (drag_->take.has_value())
        {
            const std::uint64_t one = snap(drag_->place.frame);
            const std::uint64_t other = snap(place.frame);
            return with_choice(now, drag_->place.lane,
                               {std::min(one, other), std::max(one, other), *drag_->take});
        }
        if (!drag_->clip.has_value())
        {
            return std::nullopt;
        }
        const std::optional<ClipAddress> address = address_of(now, drag_->clip->clip());
        if (!address.has_value())
        {
            return std::nullopt;
        }
        const StoredTake* const take =
            around.desk.take(now.lanes[address->lane].clips[address->index].path);
        return drag_->clip->applied(now, around.editor.selection(), place, snap,
                                    take != nullptr ? take->frames() : 0);
    }

    void LaneCanvas::select_in_box(const Rect& box, const std::vector<LaneRow>& rows,
                                   const TimelineScale& scale, const Surroundings& around) const
    {
        ClipSelection selection = drag_->kept;
        const Arrangement& now = around.desk.arrangement();
        for (std::size_t lane = 0; lane < rows.size(); ++lane)
        {
            for (const ClipBox& clip : heard_boxes(now.lanes[lane], rows[lane], scale))
            {
                if (touch(clip.rect, box))
                {
                    selection.insert(now.lanes[lane].clips[clip.clip].id);
                }
            }
        }
        around.editor.select(std::move(selection));
    }

    std::optional<Arrangement> LaneCanvas::work_pointer(const Canvas& canvas, const Press& press,
                                                        const std::vector<LaneRow>& rows,
                                                        const TimelineLook& look,
                                                        const Surroundings& around)
    {
        const Vec2 point = canvas.from_screen(ImGui::GetIO().MousePos);
        const LanePlace place{look.scale.frame_of_x(point.x), nearest_lane(rows, point.y)};
        const Target target = target_at(around.desk.arrangement(), rows, look.scale, point);
        if (press.menu && target.clip.has_value())
        {
            if (around.editor.selection().count(*target.clip) == 0)
            {
                around.editor.select({*target.clip});
            }
            ImGui::OpenPopup("clip_menu");
        }
        if (press.hovered && !drag_.has_value() && target.clip.has_value())
        {
            shape_pointer(target.grip);
        }
        if (press.held && !drag_.has_value())
        {
            take_hold(target, point, place, around);
        }
        if (!drag_.has_value())
        {
            return std::nullopt;
        }

        drag_->has_moved = drag_->has_moved ||
                           std::fabs(point.x - drag_->from.x) > K_DRAG_START ||
                           std::fabs(point.y - drag_->from.y) > K_DRAG_START;
        const bool is_box =
            drag_->has_moved && !drag_->clip.has_value() && !drag_->take.has_value();
        if (is_box)
        {
            const Rect box = rect_between(drag_->from, point);
            select_in_box(box, rows, look.scale, around);
            canvas.fill(box, with_opacity(palette().accent, 0.12f));
            canvas.outline(box, palette().accent);
        }
        std::optional<Arrangement> preview = edited(place, look, around);
        if (press.held)
        {
            return preview;
        }
        if (preview.has_value())
        {
            around.desk.commit(std::move(*preview));
        }
        else if (!drag_->has_moved && target.clip.has_value() && !ImGui::GetIO().KeyShift)
        {
            // A click inside a group leaves the clip alone in it.
            around.editor.select({*target.clip});
        }
        drag_.reset();
        return std::nullopt;
    }

    void LaneCanvas::draw_menu(const Surroundings& around)
    {
        if (!ImGui::BeginPopup("clip_menu"))
        {
            return;
        }
        if (ImGui::MenuItem("Split at the playhead", "S"))
        {
            around.editor.split(around.desk, around.tape.transport().position_frames());
        }
        if (ImGui::MenuItem("Duplicate", "Ctrl+D"))
        {
            around.editor.duplicate(around.desk);
        }
        if (ImGui::MenuItem("Copy", "Ctrl+C"))
        {
            around.editor.copy(around.desk);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Remove", "Delete"))
        {
            around.editor.remove(around.desk);
        }
        ImGui::EndPopup();
    }

    std::optional<LaneCanvas::DroppedFile>
    LaneCanvas::draw(const Canvas& canvas, Vec2 size, const std::vector<LaneRow>& rows,
                     const TimelineLook& look, const Surroundings& around)
    {
        const Palette& colors = palette();
        canvas.fill({0.0f, 0.0f, size.x, size.y}, colors.background);
        for (std::size_t lane = 0; lane < rows.size(); ++lane)
        {
            const bool is_selected = lane == around.tracks.selected();
            canvas.fill({0.0f, rows[lane].top, size.x, rows[lane].height()},
                        is_selected ? mix(colors.well, colors.ink, 0.05f) : colors.well);
        }
        draw_grid(canvas, size, look, around.tape.musical_clock());

        const Press press = press_area(canvas, "lanes", {0.0f, 0.0f, size.x, size.y});
        std::optional<DroppedFile> dropped;
        if (const std::string path = dropped_file(); !path.empty() && !rows.empty())
        {
            const Vec2 point = canvas.from_screen(ImGui::GetIO().MousePos);
            dropped = DroppedFile{path,
                                  {look.scale.frame_of_x(point.x), nearest_lane(rows, point.y)}};
        }
        around.editor.follow(around.desk.arrangement());
        ImDrawList* const draw = canvas.draw();
        // The box over empty lanes is worked out first and drawn last.
        draw->ChannelsSplit(2);
        draw->ChannelsSetCurrent(1);
        const std::optional<Arrangement> preview =
            rows.empty() ? std::nullopt : work_pointer(canvas, press, rows, look, around);
        draw->ChannelsSetCurrent(0);
        const Arrangement& shown = preview.has_value() ? *preview : around.desk.arrangement();
        for (std::size_t lane = 0; lane < rows.size(); ++lane)
        {
            draw_lane(canvas, size.x, shown.lanes[lane], rows[lane], look.scale,
                      around.lanes.track_color(lane), around);
        }
        const std::optional<LiveTake> live = around.takes.live_take();
        if (live.has_value() && live->lane < rows.size())
        {
            draw_live_take(canvas, size.x, *live, rows[live->lane], look.scale);
        }
        draw->ChannelsMerge();
        draw_menu(around);
        return dropped;
    }
} // namespace ui
