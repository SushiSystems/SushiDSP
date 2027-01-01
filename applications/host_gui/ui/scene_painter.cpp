/**************************************************************************/
/* scene_painter.cpp                                                      */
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
 * @file scene_painter.cpp
 * @brief Implements the painter of lit room shapes.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/scene_painter.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the depth shapes are cut at, a little past the camera's near plane.
        constexpr double K_CUT_DEPTH = 1.2 * SceneCamera::K_NEAR_PLANE;

        /// @brief Holds the direction the light comes from, of unit length.
        constexpr Point3 K_LIGHT{-0.36, -0.48, 0.80};

        /// @brief Holds how much light a face gets that is turned away from it.
        constexpr double K_AMBIENT = 0.58;

        /// @brief Lists the corners of a box's six faces.
        constexpr std::array<std::array<std::uint8_t, 4>, 6> K_FACES = {{{0, 1, 2, 3},
                                                                         {4, 5, 6, 7},
                                                                         {0, 1, 5, 4},
                                                                         {1, 2, 6, 5},
                                                                         {2, 3, 7, 6},
                                                                         {3, 0, 4, 7}}};

        /// @brief Returns a - b.
        Point3 minus(const Point3& a, const Point3& b) noexcept
        {
            return Point3{a.x - b.x, a.y - b.y, a.z - b.z};
        }

        /// @brief Returns the dot product.
        double dot(const Point3& a, const Point3& b) noexcept
        {
            return a.x * b.x + a.y * b.y + a.z * b.z;
        }

        /// @brief Returns the square of the distance between two points.
        double distance_squared(const Point3& a, const Point3& b) noexcept
        {
            const Point3 offset = minus(a, b);
            return dot(offset, offset);
        }

        /// @brief Returns a color in the light a direction gets, shaded by the active theme.
        Color lit(Color color, const Point3& normal) noexcept
        {
            const double length = std::sqrt(dot(normal, normal));
            const double toward = length > 0.0 ? std::max(0.0, dot(normal, K_LIGHT) / length) : 0.0;
            const double light = K_AMBIENT + (1.0 - K_AMBIENT) * toward;
            return shade_albedo(color, theme_light(), static_cast<float>(light));
        }

        /// @brief Returns the point halfway between two others.
        Point3 halfway(const Point3& a, const Point3& b) noexcept
        {
            return Point3{0.5 * (a.x + b.x), 0.5 * (a.y + b.y), 0.5 * (a.z + b.z)};
        }

        /// @brief Returns the middle of a box.
        Point3 middle_of(const BoxPiece& piece) noexcept
        {
            return halfway(piece.corners[0], piece.corners[6]);
        }

        /// @brief Returns the middle of a rod.
        Point3 middle_of(const RodPiece& piece) noexcept
        {
            return halfway(piece.from, piece.to);
        }

        /// @brief Returns a corner of a decal, which is small enough to stand for its middle.
        Point3 middle_of(const DecalPiece& piece) noexcept
        {
            return piece.corners.empty() ? Point3{} : piece.corners.front();
        }

        /// @brief Returns the middle of a piece, which orders the pieces of an object.
        Point3 middle_of(const ScenePiece& piece)
        {
            return std::visit(
                [](const auto& held)
                {
                    return middle_of(held);
                },
                piece);
        }
    } // namespace

    std::vector<Point3> cut_to_view(const SceneCamera::View& view,
                                    const std::vector<Point3>& corners)
    {
        std::vector<Point3> kept;
        kept.reserve(corners.size() + 1);
        for (std::size_t index = 0; index < corners.size(); ++index)
        {
            const Point3& here = corners[index];
            const Point3& next = corners[(index + 1) % corners.size()];
            const double depth = view.depth_of(here) - K_CUT_DEPTH;
            const double next_depth = view.depth_of(next) - K_CUT_DEPTH;
            if (depth >= 0.0)
            {
                kept.push_back(here);
            }
            if ((depth >= 0.0) != (next_depth >= 0.0))
            {
                const double along = depth / (depth - next_depth);
                kept.push_back(Point3{here.x + (next.x - here.x) * along,
                                      here.y + (next.y - here.y) * along,
                                      here.z + (next.z - here.z) * along});
            }
        }
        return kept;
    }

    ScenePainter::ScenePainter(ImDrawList* draw, const SceneCamera& camera, float opacity)
        : draw_(draw), view_(camera.view()), opacity_(opacity), kept_flags_(draw->Flags)
    {
        draw_->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    }

    ScenePainter::~ScenePainter()
    {
        draw_->Flags = kept_flags_;
    }

    const Point3& ScenePainter::eye() const noexcept
    {
        return view_.eye();
    }

    ImU32 ScenePainter::paint(Color color) const noexcept
    {
        return to_imu32(with_opacity(color, opacity_));
    }

    void ScenePainter::fill(const std::vector<Point3>& corners, Color color)
    {
        const std::vector<Point3> kept = cut_to_view(view_, corners);
        if (kept.size() < 3)
        {
            return;
        }
        for (const Point3& corner : kept)
        {
            const Vec2 at = view_.project(corner).screen;
            draw_->PathLineTo(ImVec2(at.x, at.y));
        }
        draw_->PathFillConvex(paint(color));
    }

    void ScenePainter::fill_lit(const std::vector<Point3>& corners, const Point3& normal,
                                Color color)
    {
        fill(corners, lit(color, normal));
    }

    void ScenePainter::line(const Point3& from, const Point3& to, Color color, float pixels)
    {
        const std::vector<Point3> kept = cut_to_view(view_, {from, to});
        if (kept.size() < 2)
        {
            return;
        }
        const Vec2 a = view_.project(kept[0]).screen;
        const Vec2 b = view_.project(kept[1]).screen;
        draw_->AddLine(ImVec2(a.x, a.y), ImVec2(b.x, b.y), paint(color), pixels);
    }

    void ScenePainter::draw(const RodPiece& piece)
    {
        const std::vector<Point3> kept = cut_to_view(view_, {piece.from, piece.to});
        if (kept.size() < 2)
        {
            return;
        }
        const Point3 middle{0.5 * (kept[0].x + kept[1].x), 0.5 * (kept[0].y + kept[1].y),
                            0.5 * (kept[0].z + kept[1].z)};
        // One metre across the view at the rod's depth, in pixels.
        const SceneCamera::Projection at = view_.project(middle);
        const SceneCamera::Projection above =
            view_.project(Point3{middle.x, middle.y, middle.z + 0.01});
        const double metre =
            100.0 * std::hypot(static_cast<double>(above.screen.x - at.screen.x),
                               static_cast<double>(above.screen.y - at.screen.y));
        const float pixels =
            std::clamp(static_cast<float>(piece.width_m * metre), 1.2f, 60.0f);
        line(kept[0], kept[1], tint_albedo(piece.color, theme_light()), pixels);
    }

    void ScenePainter::draw(const BoxPiece& piece)
    {
        const Point3 centre = middle_of(piece);
        std::vector<Point3> corners(4);
        for (const std::array<std::uint8_t, 4>& face : K_FACES)
        {
            Point3 middle{};
            for (std::size_t corner = 0; corner < face.size(); ++corner)
            {
                corners[corner] = piece.corners[face[corner]];
                middle.x += 0.25 * corners[corner].x;
                middle.y += 0.25 * corners[corner].y;
                middle.z += 0.25 * corners[corner].z;
            }
            // A face of a box points away from the box's centre.
            const Point3 normal = minus(middle, centre);
            if (dot(normal, minus(view_.eye(), middle)) > 0.0)
            {
                fill_lit(corners, normal, piece.color);
            }
        }
    }

    void ScenePainter::draw(const DecalPiece& piece)
    {
        if (!piece.corners.empty() &&
            dot(piece.facing, minus(view_.eye(), piece.corners.front())) > 0.0)
        {
            fill(piece.corners,
                 piece.lit ? lit(piece.color, piece.facing) : tint_albedo(piece.color, theme_light()));
        }
    }

    void ScenePainter::frame(const SceneBox& box, Color color, float pixels)
    {
        for (const std::array<std::uint8_t, 2>& edge : K_BOX_EDGES)
        {
            line(box[edge[0]], box[edge[1]], color, pixels);
        }
    }

    void ScenePainter::piece(const ScenePiece& piece)
    {
        std::visit(
            [this](const auto& held)
            {
                draw(held);
            },
            piece);
    }

    void ScenePainter::objects(std::vector<SceneObject>& objects)
    {
        const Point3 eye = view_.eye();
        std::sort(objects.begin(), objects.end(),
                  [&eye](const SceneObject& left, const SceneObject& right)
                  {
                      return distance_squared(left.anchor, eye) >
                             distance_squared(right.anchor, eye);
                  });
        for (SceneObject& object : objects)
        {
            if (!object.ordered)
            {
                std::sort(object.pieces.begin(), object.pieces.end(),
                          [&eye](const ScenePiece& left, const ScenePiece& right)
                          {
                              return distance_squared(middle_of(left), eye) >
                                     distance_squared(middle_of(right), eye);
                          });
            }
            for (const ScenePiece& shape : object.pieces)
            {
                piece(shape);
            }
        }
    }
} // namespace ui
