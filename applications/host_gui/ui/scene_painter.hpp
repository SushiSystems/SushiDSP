/**************************************************************************/
/* scene_painter.hpp                                                      */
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
 * @file scene_painter.hpp
 * @brief Declares the painter that puts lit room shapes on an ImGui draw list.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <vector>

#include <imgui.h>

#include "ui/geometry.hpp"
#include "ui/scene_camera.hpp"
#include "ui/scene_model.hpp"

namespace ui
{
    /// @brief Cuts away the part of a flat convex shape that is not in front of the camera.
    /// @return The rest; empty when nothing is left.
    std::vector<Point3> cut_to_view(const SceneCamera::View& view,
                                    const std::vector<Point3>& corners);

    /// @brief Draws shapes through a camera, the farthest first. Lives for one room of one frame;
    /// while it does, the draw list fills without smoothed edges, so that neighbouring faces meet.
    class ScenePainter
    {
        public:
            /// @brief Binds the painter to a draw list and a camera.
            /// @param opacity Multiplies every color's alpha.
            ScenePainter(ImDrawList* draw, const SceneCamera& camera, float opacity = 1.0f);
            ~ScenePainter();
            ScenePainter(const ScenePainter&) = delete;
            ScenePainter& operator=(const ScenePainter&) = delete;
            ScenePainter(ScenePainter&&) = delete;
            ScenePainter& operator=(ScenePainter&&) = delete;

            /// @brief Reads the camera's position.
            const Point3& eye() const noexcept;

            /// @brief Fills a flat convex shape.
            void fill(const std::vector<Point3>& corners, Color color);

            /// @brief Fills a flat convex shape in the light its direction gets.
            /// @param normal The direction the shape faces.
            void fill_lit(const std::vector<Point3>& corners, const Point3& normal, Color color);

            /// @brief Draws a line of a thickness in pixels.
            void line(const Point3& from, const Point3& to, Color color, float pixels = 1.0f);

            /// @brief Draws a rod, thinner the farther it is.
            void draw(const RodPiece& piece);

            /// @brief Draws the faces of a box the camera sees.
            void draw(const BoxPiece& piece);

            /// @brief Draws a flat shape when the camera is on the side it faces.
            void draw(const DecalPiece& piece);

            /// @brief Draws a box's edges.
            void frame(const SceneBox& box, Color color, float pixels);

            /// @brief Draws objects, the farthest first.
            void objects(std::vector<SceneObject>& objects);

        private:
            /// @brief Draws one piece.
            void piece(const ScenePiece& piece);

            /// @brief Converts a color at the painter's opacity.
            ImU32 paint(Color color) const noexcept;

            ImDrawList* draw_;
            SceneCamera::View view_;
            float opacity_;
            ImDrawListFlags kept_flags_;
    };
} // namespace ui
