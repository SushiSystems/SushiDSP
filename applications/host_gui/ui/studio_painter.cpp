/**************************************************************************/
/* studio_painter.cpp                                                     */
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
 * @file studio_painter.cpp
 * @brief Implements the drawing of the rooms.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/studio_painter.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include <imgui.h>

#include "ui/scene_painter.hpp"
#include "ui/shell_painter.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the most furnishings without a place that are drawn in one room.
        constexpr std::size_t K_CROWD = 700;

        /// @brief Reports whether two items are the same thing.
        bool same_item(const SceneItem& left, const SceneItem& right) noexcept
        {
            return left.kind == right.kind && left.id == right.id;
        }

        /// @brief Returns the outline of an item on the floor.
        std::vector<Point3> ring_round(const Point3& centre, double radius)
        {
            constexpr int K_POINTS = 36;
            std::vector<Point3> ring;
            for (int point = 0; point < K_POINTS; ++point)
            {
                const double angle = 6.28318530717958647692 * point / K_POINTS;
                ring.push_back({centre.x + radius * std::cos(angle),
                                centre.y + radius * std::sin(angle), 0.012});
            }
            return ring;
        }

        /// @brief Marks the item someone selected or points at: a ring on the floor and an arrow
        /// the way it faces.
        void mark_item(ScenePainter& painter, const SceneItem& item, Color color, float pixels)
        {
            const double radius = item.kind == SceneItemKind::Cabinet      ? 0.62
                                  : item.kind == SceneItemKind::Furnishing ? 0.75
                                  : item.kind == SceneItemKind::Listener   ? 0.42
                                                                           : 0.22;
            const std::vector<Point3> ring = ring_round(item.position, radius);
            for (std::size_t point = 0; point < ring.size(); ++point)
            {
                painter.line(ring[point], ring[(point + 1) % ring.size()], color, pixels);
            }
            if (item.kind == SceneItemKind::Furnishing)
            {
                return;
            }
            const auto toward = [&item](double reach, double aside)
            {
                return Point3{item.position.x + reach * std::cos(item.yaw_rad) -
                                  aside * std::sin(item.yaw_rad),
                              item.position.y + reach * std::sin(item.yaw_rad) +
                                  aside * std::cos(item.yaw_rad),
                              0.012};
            };
            const double tip_m = radius + 0.28;
            painter.line(toward(radius, 0.0), toward(tip_m, 0.0), color, pixels);
            painter.line(toward(tip_m - 0.1, 0.08), toward(tip_m, 0.0), color, pixels);
            painter.line(toward(tip_m - 0.1, -0.08), toward(tip_m, 0.0), color, pixels);
        }

        /// @brief Draws the names of the rooms and the numbers of the microphones and cabinets.
        void draw_labels(const Canvas& canvas, const StudioStage& stage, std::size_t room)
        {
            const Palette& colors = palette();
            std::vector<Vec2> badges;
            for (const StudioPlan::Place& place : stage.plan().places)
            {
                const SceneCamera::View view = stage.camera_at(place).view();
                const auto badge = [&](const Point3& at, const std::string& text, Color color)
                {
                    const SceneCamera::Projection seen = view.project(at);
                    if (seen.visible)
                    {
                        Vec2 centre = canvas.from_screen(ImVec2(seen.screen.x, seen.screen.y));
                        // Badges of gear that stands close together sit side by side.
                        for (const Vec2& other : badges)
                        {
                            if (std::hypot(centre.x - other.x, centre.y - other.y) < 21.0f)
                            {
                                centre = {other.x + 22.0f, other.y};
                            }
                        }
                        badges.push_back(centre);
                        canvas.disc(centre, 10.5f, rgba(20, 13, 11, 190));
                        canvas.disc(centre, 9.0f, color);
                        canvas.text(centre, text,
                                    {FontFace::Condensed, 13.5f, rgba(24, 15, 12), Align::Centre});
                    }
                };
                const SushiDSP::Room::Arrangement& arrangement = stage.rooms()[place.room];
                std::size_t number = 0;
                for (const SushiDSP::Room::MicrophonePlacement& mic : arrangement.microphones())
                {
                    badge({mic.pose.position.x, mic.pose.position.y, mic.pose.position.z + 0.17},
                          std::to_string(++number), rgba(243, 234, 219));
                }
                number = 0;
                for (const SushiDSP::Room::SourcePlacement& source : arrangement.sources())
                {
                    const double top = source.pose.position.z + 0.5 * source.cabinet.height_m + 0.42;
                    ++number;
                    if (arrangement.sources().size() > 1)
                    {
                        badge({source.pose.position.x, source.pose.position.y, top},
                              "C" + std::to_string(number), colors.first_cable);
                    }
                }
                if (stage.plan().places.size() > 1)
                {
                    const SceneCamera::Projection seen =
                        view.project({0.5 * place.size.x, 0.5 * place.size.y, place.size.z + 0.35});
                    if (seen.visible)
                    {
                        text_plate(canvas, canvas.from_screen(ImVec2(seen.screen.x, seen.screen.y)),
                                   std::to_string(place.room + 1) + "  " + stage.name_of(place.room),
                                   {FontFace::Condensed, 18.0f,
                                    place.room == room ? rgba(255, 196, 92) : rgba(243, 234, 219),
                                    Align::Centre});
                    }
                }
            }
        }
    } // namespace

    void draw_studio(const Canvas& canvas, const Rect& rect, const StudioStage& stage,
                     const StudioMarks& marks,
                     const std::vector<std::vector<CabinetLook>>& looks)
    {
        const Palette& colors = palette();
        canvas.shade(rect, colors.stage_light, colors.stage_dark);
        const ImVec2 from = canvas.at({rect.x, rect.y});
        const ImVec2 to = canvas.at({rect.x + rect.w, rect.y + rect.h});

        std::vector<StudioPlan::Place> places = stage.plan().places;
        const Point3 eye = stage.camera().view().eye();
        std::sort(places.begin(), places.end(),
                  [&eye](const StudioPlan::Place& left, const StudioPlan::Place& right)
                  {
                      const double left_x = left.origin.x + 0.5 * left.size.x - eye.x;
                      const double right_x = right.origin.x + 0.5 * right.size.x - eye.x;
                      return std::fabs(left_x) > std::fabs(right_x);
                  });
        canvas.draw()->PushClipRect(from, to, true);
        for (const StudioPlan::Place& place : places)
        {
            const SushiDSP::Room::Arrangement& arrangement = stage.rooms()[place.room];
            ScenePainter painter(canvas.draw(), stage.camera_at(place));
            paint_shell(painter, arrangement.shell(), true);
            if (marks.landing == place.room)
            {
                painter.fill({{0.0, 0.0, 0.01},
                              {place.size.x, 0.0, 0.01},
                              {place.size.x, place.size.y, 0.01},
                              {0.0, place.size.y, 0.01}},
                             with_opacity(colors.accent, 0.3f));
            }
            for (const SceneItem& item : scene_items(arrangement))
            {
                const bool chosen =
                    marks.selection.room == place.room &&
                                    marks.selection.item.has_value() &&
                                    same_item(*marks.selection.item, item);
                const bool pointed = marks.hovered.has_value() &&
                                     marks.hovered->room == place.room &&
                                     same_item(marks.hovered->item, item);
                if (chosen || pointed)
                {
                    mark_item(painter, item,
                              chosen ? rgba(255, 196, 92) : rgba(255, 255, 255, 150),
                              canvas.scale() * (chosen ? 2.4f : 1.5f));
                }
            }
            std::vector<SceneObject> objects = room_objects(arrangement, looks[place.room], K_CROWD);
            painter.objects(objects);
        }
        draw_labels(canvas, stage, marks.selection.room);
        canvas.draw()->PopClipRect();
    }
} // namespace ui
