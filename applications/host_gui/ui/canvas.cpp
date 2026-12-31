/**************************************************************************/
/* canvas.cpp                                                             */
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
 * @file canvas.cpp
 * @brief Implements the drawing surface in design units.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/canvas.hpp"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstddef>

#include <imgui_internal.h>

#include "ui/theme.hpp"

namespace ui
{
    Canvas::Canvas(ImDrawList* draw, ImVec2 origin, float scale, float opacity) noexcept
        : draw_(draw), origin_(origin), scale_(scale), opacity_(opacity)
    {

    }

    Canvas Canvas::moved(Vec2 origin) const noexcept
    {
        return Canvas(draw_, at(origin), scale_, opacity_);
    }

    Canvas Canvas::scaled(float factor) const noexcept
    {
        return Canvas(draw_, origin_, scale_ * factor, opacity_);
    }

    Canvas Canvas::faded(float opacity) const noexcept
    {
        return Canvas(draw_, origin_, scale_, opacity_ * opacity);
    }

    ImDrawList* Canvas::draw() const noexcept
    {
        return draw_;
    }

    float Canvas::scale() const noexcept
    {
        return scale_;
    }

    float Canvas::opacity() const noexcept
    {
        return opacity_;
    }

    ImVec2 Canvas::at(Vec2 point) const noexcept
    {
        return ImVec2(origin_.x + point.x * scale_, origin_.y + point.y * scale_);
    }

    Vec2 Canvas::from_screen(ImVec2 point) const noexcept
    {
        return Vec2{(point.x - origin_.x) / scale_, (point.y - origin_.y) / scale_};
    }

    ImU32 Canvas::paint(Color color) const noexcept
    {
        return to_imu32(with_opacity(color, opacity_));
    }

    template <typename Shape>
    void Canvas::shaded(float top_y, float bottom_y, Color top, Color bottom, Shape&& shape) const
    {
        const int first = draw_->VtxBuffer.Size;
        shape(paint(top));
        const ImVec4 from = to_imvec4(with_opacity(top, opacity_));
        const ImVec4 to = to_imvec4(with_opacity(bottom, opacity_));
        const float span = std::max(bottom_y - top_y, 1.0e-3f);
        const float solid = std::max(from.w, 1.0f / 255.0f);
        for (int index = first; index < draw_->VtxBuffer.Size; ++index)
        {
            ImDrawVert& vertex = draw_->VtxBuffer[index];
            const float along = std::clamp((vertex.pos.y - top_y) / span, 0.0f, 1.0f);
            // The shape's own alpha carries its smoothed edge.
            const float edge = ImGui::ColorConvertU32ToFloat4(vertex.col).w / solid;
            ImVec4 color = ImLerp(from, to, along);
            color.w *= edge;
            vertex.col = ImGui::ColorConvertFloat4ToU32(color);
        }
    }

    void Canvas::fill(const Rect& rect, Color color, float radius) const
    {
        draw_->AddRectFilled(at({rect.x, rect.y}), at({rect.x + rect.w, rect.y + rect.h}),
                             paint(color), radius * scale_);
    }

    void Canvas::shade(const Rect& rect, Color top, Color bottom, float radius) const
    {
        const ImVec2 from = at({rect.x, rect.y});
        const ImVec2 to = at({rect.x + rect.w, rect.y + rect.h});
        shaded(from.y, to.y, top, bottom,
               [&](ImU32 color)
               {
                   draw_->AddRectFilled(from, to, color, radius * scale_);
               });
    }

    void Canvas::outline(const Rect& rect, Color color, float radius, float thickness) const
    {
        draw_->AddRect(at({rect.x, rect.y}), at({rect.x + rect.w, rect.y + rect.h}), paint(color),
                       radius * scale_, 0, std::max(1.0f, thickness * scale_));
    }

    void Canvas::dashes(const Rect& rect, Color color, float thickness) const
    {
        constexpr float K_DASH = 6.0f;
        const auto side = [&](Vec2 from, Vec2 to)
        {
            const float length = std::max(to.x - from.x, to.y - from.y);
            const Vec2 step{to.x > from.x ? 1.0f : 0.0f, to.y > from.y ? 1.0f : 0.0f};
            for (float along = 0.0f; along < length; along += 2.0f * K_DASH)
            {
                const float end = std::min(along + K_DASH, length);
                line({from.x + step.x * along, from.y + step.y * along},
                     {from.x + step.x * end, from.y + step.y * end}, color, thickness);
            }
        };
        const float right = rect.x + rect.w;
        const float bottom = rect.y + rect.h;
        side({rect.x, rect.y}, {right, rect.y});
        side({rect.x, bottom}, {right, bottom});
        side({rect.x, rect.y}, {rect.x, bottom});
        side({right, rect.y}, {right, bottom});
    }

    void Canvas::disc(Vec2 centre, float radius, Color color) const
    {
        draw_->AddCircleFilled(at(centre), radius * scale_, paint(color));
    }

    void Canvas::shade_disc(Vec2 centre, float radius, Color top, Color bottom) const
    {
        const ImVec2 middle = at(centre);
        const float reach = radius * scale_;
        shaded(middle.y - reach, middle.y + reach, top, bottom,
               [&](ImU32 color)
               {
                   draw_->AddCircleFilled(middle, reach, color);
               });
    }

    void Canvas::ring(Vec2 centre, float radius, Color color, float thickness) const
    {
        draw_->AddCircle(at(centre), radius * scale_, paint(color), 0,
                         std::max(1.0f, thickness * scale_));
    }

    void Canvas::arc(Vec2 centre, float radius, float from_rad, float to_rad, Color color,
                     float thickness) const
    {
        draw_->PathArcTo(at(centre), radius * scale_, from_rad, to_rad);
        draw_->PathStroke(paint(color), 0, std::max(1.0f, thickness * scale_));
    }

    void Canvas::line(Vec2 from, Vec2 to, Color color, float thickness) const
    {
        draw_->AddLine(at(from), at(to), paint(color), std::max(1.0f, thickness * scale_));
    }

    void Canvas::lines(std::initializer_list<Vec2> points, Color color, float thickness,
                       bool closed) const
    {
        for (const Vec2 point : points)
        {
            draw_->PathLineTo(at(point));
        }
        draw_->PathStroke(paint(color), closed ? ImDrawFlags_Closed : 0,
                          std::max(1.0f, thickness * scale_));
    }

    void Canvas::rounded(const std::vector<Vec2>& corners, float radius, Color color,
                         float thickness) const
    {
        const auto between = [](Vec2 from, Vec2 to)
        {
            return std::max(std::fabs(to.x - from.x), std::fabs(to.y - from.y));
        };
        const auto toward = [&between](Vec2 from, Vec2 to, float distance)
        {
            const float share = distance / std::max(between(from, to), 1.0e-3f);
            return Vec2{from.x + (to.x - from.x) * share, from.y + (to.y - from.y) * share};
        };
        std::vector<Vec2> points;
        for (const Vec2 corner : corners)
        {
            if (points.empty() || between(points.back(), corner) > 0.01f)
            {
                points.push_back(corner);
            }
        }
        for (std::size_t index = 0; index < points.size(); ++index)
        {
            if (index == 0 || index + 1 == points.size())
            {
                draw_->PathLineTo(at(points[index]));
                continue;
            }
            const Vec2 before = points[index - 1];
            const Vec2 corner = points[index];
            const Vec2 after = points[index + 1];
            const float reach =
                std::min({radius, 0.5f * between(before, corner), 0.5f * between(corner, after)});
            draw_->PathLineTo(at(toward(corner, before, reach)));
            draw_->PathBezierQuadraticCurveTo(at(corner), at(toward(corner, after, reach)));
        }
        draw_->PathStroke(paint(color), 0, std::max(1.0f, thickness * scale_));
    }

    void Canvas::polygon(std::initializer_list<Vec2> points, Color color) const
    {
        for (const Vec2 point : points)
        {
            draw_->PathLineTo(at(point));
        }
        draw_->PathFillConvex(paint(color));
    }

    void Canvas::text(Vec2 position, const std::string& text, const TextStyle& style) const
    {
        const float pixels = style.size * scale_;
        ImVec2 where = at(position);
        if (style.align != Align::Left)
        {
            const float width = text_width(text, style) * scale_;
            where.x -= style.align == Align::Centre ? 0.5f * width : width;
        }
        // The capitals' middle stands a little under the middle of the line's box.
        where.y -= 0.545f * pixels;
        draw_->AddText(font_for(style.face, pixels), pixels,
                       ImVec2(static_cast<float>(static_cast<int>(where.x + 0.5f)),
                              static_cast<float>(static_cast<int>(where.y + 0.5f))),
                       paint(style.color), text.c_str());
    }

    bool Canvas::text_within(Vec2 position, float width, const std::string& text,
                             const TextStyle& style) const
    {
        if (text_width(text, style) <= width)
        {
            this->text(position, text, style);
            return false;
        }
        const std::string ellipsis = "...";
        const float room = std::max(0.0f, width - text_width(ellipsis, style)) * scale_;
        const float pixels = style.size * scale_;
        const char* stopped = text.c_str();
        font_for(style.face, pixels)
            ->CalcTextSizeA(pixels, std::max(room, 1.0f), 0.0f, text.c_str(), nullptr, &stopped);
        const std::size_t kept = static_cast<std::size_t>(stopped - text.c_str());
        this->text(position, text.substr(0, kept) + ellipsis, style);
        return true;
    }

    float Canvas::text_width(const std::string& text, const TextStyle& style) const
    {
        const float pixels = style.size * scale_;
        return font_for(style.face, pixels)
                   ->CalcTextSizeA(pixels, FLT_MAX, 0.0f, text.c_str())
                   .x /
               scale_;
    }
} // namespace ui
