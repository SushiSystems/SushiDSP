/**************************************************************************/
/* cabinet_stage.cpp                                                      */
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
 * @file cabinet_stage.cpp
 * @brief Implements the view in which a cabinet is turned and its speakers are picked.
 * @author Mustafa Garip
 */

#include "ui/cabinet_stage.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

#include <imgui.h>

#include "cabinet_shape.hpp"
#include "ui/cabinet_model.hpp"
#include "ui/scene_painter.hpp"
#include "ui/scene_solids.hpp"
#include "ui/speaker_name.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::Room::SourcePlacement;

        constexpr double K_PI = 3.14159265358979323846;
        constexpr double K_VIEW_RAD = 0.42;
        constexpr double K_ASIDE_RAD = 0.42;
        constexpr double K_OVER_RAD = 0.22;
        constexpr double K_TURN_PER_PIXEL = 0.008;

        /// @brief Holds the farthest a pointer may slip and still have clicked, in units.
        constexpr float K_CLICK_SLIP = 4.0f;

        /// @brief Reports whether a point lies inside a convex outline.
        bool is_inside(const std::vector<Vec2>& outline, Vec2 point)
        {
            bool left = false;
            bool right = false;
            for (std::size_t index = 0; index < outline.size(); ++index)
            {
                const Vec2 a = outline[index];
                const Vec2 b = outline[(index + 1) % outline.size()];
                const float turn = (b.x - a.x) * (point.y - a.y) - (b.y - a.y) * (point.x - a.x);
                left = left || turn < 0.0f;
                right = right || turn > 0.0f;
            }
            return !(left && right);
        }

        /// @brief Returns a point of the baffle's space.
        Point3 point_at(const SourcePlacement& placed, std::uint32_t driver, double in_front,
                        double aside, double above)
        {
            const SushiDSP::room::Vec3 at =
                microphone_on_cone(placed.pose, placed.cabinet, driver, in_front, aside, above)
                    .position;
            return {at.x, at.y, at.z};
        }

        /// @brief Builds the microphone of a computed response where it stands.
        SceneObject close_microphone(const SourcePlacement& placed,
                                     const SushiDSP::ComputedMicrophone& microphone)
        {
            constexpr double K_BODY = 0.15, K_HEAD = 0.035;
            const std::uint32_t driver =
                std::min(microphone.speaker, placed.cabinet.driver_count() - 1u);
            const double side = placed.cabinet.driver_left_m(driver) < 0.0 ? -1.0 : 1.0;
            const double way = microphone.behind ? -1.0 : 1.0;
            const double away = 0.001 * static_cast<double>(microphone.distance_mm) +
                                (microphone.behind ? placed.cabinet.depth_m : 0.0);
            const double aside = side * 0.001 * static_cast<double>(microphone.offset_mm);
            const double turn = static_cast<double>(microphone.angle_deg) * K_PI / 180.0;
            const auto along = [&](double length)
            {
                return point_at(placed, driver, way * (away + length * std::cos(turn)),
                                aside + side * length * std::sin(turn), 0.0);
            };
            SceneObject object;
            object.anchor = along(0.0);
            object.ordered = true;
            object.pieces.push_back(
                RodPiece{along(0.0), along(K_BODY), 0.024, rgba(148, 148, 152)});
            object.pieces.push_back(RodPiece{along(0.0), along(K_HEAD), 0.036, palette().accent});
            return object;
        }

        /// @brief Draws the shadow a cabinet throws on the floor.
        void draw_shadow(ScenePainter& painter, const SourcePlacement& placed)
        {
            for (const double wider : {0.10, 0.06, 0.02})
            {
                SushiDSP::room::CabinetGeometry box = placed.cabinet;
                box.baffle_width_m += 2.0 * wider;
                box.depth_m += 2.0 * wider;
                SushiDSP::Room::Pose pose = placed.pose;
                pose.position.x += wider * std::cos(pose.yaw_rad);
                pose.position.y += wider * std::sin(pose.yaw_rad);
                const SceneBox around = cabinet_box(pose, box);
                painter.draw(DecalPiece{{around[0], around[1], around[2], around[3]},
                                        {0.0, 0.0, 1.0},
                                        with_opacity(theme_light().shadow, 0.18f)});
            }
        }
    } // namespace

    CabinetStage::CabinetStage()
    {
        camera_.set_field_of_view(K_VIEW_RAD);
        face(true);
    }

    void CabinetStage::show_cloth(bool on) noexcept
    {
        cloth_ = on;
    }

    void CabinetStage::face(bool front) noexcept
    {
        const double yaw = standing_cabinet(SushiDSP::room::K_CABINET1X12).pose.yaw_rad;
        camera_.set_angles(yaw - K_ASIDE_RAD + (front ? 0.0 : K_PI), K_OVER_RAD);
    }

    void CabinetStage::aim(const Canvas& canvas, const Rect& rect, const SourcePlacement& placed)
    {
        const ImVec2 from = canvas.at({rect.x, rect.y});
        camera_.set_viewport({from.x, from.y}, {rect.w * canvas.scale(), rect.h * canvas.scale()});
        const SushiDSP::room::CabinetGeometry& box = placed.cabinet;
        const double half =
            0.5 * std::hypot(box.height_m, std::hypot(box.baffle_width_m, box.depth_m));
        const double narrow = std::min(1.0, static_cast<double>(rect.w / rect.h));
        const Point3 middle =
            point_at(placed, 0, -0.5 * box.depth_m, -box.driver_left_m(0), -box.driver_up_m(0));
        camera_.look_at(middle, closeness_ * half / (narrow * std::tan(0.5 * K_VIEW_RAD)));
    }

    std::optional<std::size_t> CabinetStage::speaker_at(const SourcePlacement& placed,
                                                        Vec2 screen) const
    {
        const Point3 eye = camera_.view().eye();
        const Point3 front = point_at(placed, 0, 1.0, 0.0, 0.0);
        const Point3 cone = cone_centre(placed.pose, placed.cabinet, 0);
        const double before =
            (eye.x - cone.x) * (front.x - cone.x) + (eye.y - cone.y) * (front.y - cone.y);
        if (before <= 0.0)
        {
            return std::nullopt;
        }
        for (std::size_t speaker = 0; speaker < placed.cabinet.driver_count(); ++speaker)
        {
            std::vector<Vec2> outline;
            for (const Point3& point : speaker_rim(placed, speaker))
            {
                outline.push_back(camera_.project(point).screen);
            }
            if (is_inside(outline, screen))
            {
                return speaker;
            }
        }
        return std::nullopt;
    }

    void CabinetStage::write_names(const Canvas& canvas, const SourcePlacement& placed,
                                   const Shown& shown) const
    {
        const std::vector<SushiDSP::CabinetSpeaker>& speakers = shown.design.build->speakers;
        for (std::size_t speaker = 0; speaker < speakers.size(); ++speaker)
        {
            const auto driver = static_cast<std::uint32_t>(speaker);
            const double radius = placed.cabinet.cone_radius_m;
            const Vec2 middle =
                camera_.project(cone_centre(placed.pose, placed.cabinet, driver)).screen;
            const bool missing = std::find(shown.missing.begin(), shown.missing.end(), speaker) !=
                                 shown.missing.end();
            if (speaker_at(placed, middle) != speaker || (cloth_ && !missing))
            {
                continue;
            }
            const Vec2 at =
                camera_.project(point_at(placed, driver, 0.0, 0.0, -0.66 * radius)).screen;
            const Vec2 edge = camera_.project(point_at(placed, driver, 0.0, radius, 0.0)).screen;
            const float width = 2.2f * std::hypot(edge.x - middle.x, edge.y - middle.y);
            canvas.text_within(canvas.from_screen({at.x, at.y}), width / canvas.scale(),
                               missing ? "not there" : name_of(speakers[speaker]),
                               {FontFace::Condensed, 14.0f,
                                missing ? palette().refusal : palette_of(ThemeKind::Dark).ink,
                               Align::Centre});
        }
    }

    void CabinetStage::draw_buttons(const Canvas& canvas, const Rect& rect)
    {
        const float y = rect.y + rect.h - 40.0f;
        if (text_button(canvas, "turn_front", {rect.x + 10.0f, y, 60.0f, 30.0f}, "Front",
                        std::nullopt, "Turn the front this way"))
        {
            face(true);
        }
        if (text_button(canvas, "turn_back", {rect.x + 76.0f, y, 60.0f, 30.0f}, "Back",
                        std::nullopt, "Turn the back this way"))
        {
            face(false);
        }
        if (text_button(canvas, "cloth", {rect.x + 142.0f, y, 60.0f, 30.0f}, "Cloth",
                        cloth_ ? std::optional<Color>(palette().accent) : std::nullopt,
                        cloth_ ? "Take the cloth off the speakers" : "Cover the speakers"))
        {
            cloth_ = !cloth_;
        }
        canvas.text({rect.x + rect.w - 12.0f, y + 15.0f},
                    "Drag to turn, the wheel comes closer. Click a speaker to exchange it.",
                    {FontFace::Regular, 13.0f, with_opacity(palette().ink, 0.78f), Align::Right});
    }

    std::optional<std::size_t> CabinetStage::draw(const Canvas& canvas, const Rect& rect,
                                                  const Shown& shown)
    {
        const SourcePlacement placed = standing_cabinet(geometry_of(*shown.design.build));
        aim(canvas, rect, placed);
        const ImGuiIO& io = ImGui::GetIO();
        const std::optional<std::size_t> pointed =
            over_ ? speaker_at(placed, {io.MousePos.x, io.MousePos.y}) : std::nullopt;

        canvas.shade(rect, palette().stage_light, palette().stage_dark, 6.0f);
        canvas.draw()->PushClipRect(canvas.at({rect.x, rect.y}),
                                    canvas.at({rect.x + rect.w, rect.y + rect.h}), true);
        {
            CabinetDetail detail;
            detail.cloth = cloth_;
            detail.lit = pointed;
            detail.mark = palette().accent;
            std::vector<SceneObject> objects{cabinet_object(placed, shown.dress, detail)};
            for (const SushiDSP::CabinetResponse& response : shown.design.responses)
            {
                if (response.is_computed())
                {
                    objects.push_back(close_microphone(placed, *response.microphone));
                }
            }
            ScenePainter painter(canvas.draw(), camera_, canvas.opacity());
            draw_shadow(painter, placed);
            painter.objects(objects);
        }
        write_names(canvas, placed, shown);
        canvas.draw()->PopClipRect();
        draw_buttons(canvas, rect);

        // The view is the last item, so a button over it takes the pointer first.
        const Press press = press_area(canvas, "cabinet", rect);
        over_ = press.hovered && !(press.held && dragged_ > K_CLICK_SLIP * canvas.scale());
        dragged_ = press.pressed ? 0.0f : dragged_;
        if (press.held)
        {
            dragged_ += std::fabs(io.MouseDelta.x) + std::fabs(io.MouseDelta.y);
            if (dragged_ > K_CLICK_SLIP * canvas.scale())
            {
                camera_.orbit(-static_cast<double>(io.MouseDelta.x) * K_TURN_PER_PIXEL,
                              static_cast<double>(io.MouseDelta.y) * K_TURN_PER_PIXEL);
            }
        }
        closeness_ = std::clamp(closeness_ * (1.0 - 0.1 * static_cast<double>(wheel_step(press))),
                                0.45, 1.6);
        if (pointed.has_value() && over_)
        {
            const bool lost = std::find(shown.missing.begin(), shown.missing.end(), *pointed) !=
                              shown.missing.end();
            const std::string name = name_of(shown.design.build->speakers[*pointed]);
            tip(lost ? name + " is not there, so the computed speaker plays. Click to choose."
                     : name + ". Click to put another speaker here");
        }
        const bool chosen =
            press.menu || (press.clicked && dragged_ <= K_CLICK_SLIP * canvas.scale());
        return chosen ? speaker_at(placed, {io.MousePos.x, io.MousePos.y}) : std::nullopt;
    }
} // namespace ui
