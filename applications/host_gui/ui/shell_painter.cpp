/**************************************************************************/
/* shell_painter.cpp                                                      */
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
 * @file shell_painter.cpp
 * @brief Draws a room's faces with their joints and patches.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/shell_painter.hpp"

#include <array>
#include <cstddef>
#include <utility>

#include "ui/geometry.hpp"
#include "ui/scene_camera.hpp"
#include "ui/scene_solids.hpp"
#include "ui/surface_layout.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::room::RoomScene;
        using SushiDSP::room::Surface;

        /// @brief Holds the thickness walls and floor are drawn with, in metres.
        constexpr double K_WALL = 0.12;

        /// @brief Draws one face: its color, its joints and its patches.
        void paint_face(ScenePainter& painter, const RoomScene& shell, Surface surface, bool joints)
        {
            const SurfaceFrame frame = surface_frame(surface, shell.dimensions);
            const auto material = shell.surfaces[static_cast<std::size_t>(surface)];
            const auto lay = [&](SushiDSP::room::MaterialId laid, double left, double bottom,
                                 double width, double height)
            {
                const MaterialLook& look = material_look(laid);
                painter.fill_lit({frame.at(left, bottom), frame.at(left + width, bottom),
                                  frame.at(left + width, bottom + height),
                                  frame.at(left, bottom + height)},
                                 frame.inward, look.base);
                if (!joints)
                {
                    return;
                }
                const ThemeLight lighting = theme_light();
                for (const std::pair<Vec2, Vec2>& joint : joints_of(look, width, height))
                {
                    painter.line(frame.at(left + static_cast<double>(joint.first.x),
                                          bottom + static_cast<double>(joint.first.y)),
                                 frame.at(left + static_cast<double>(joint.second.x),
                                          bottom + static_cast<double>(joint.second.y)),
                                 with_opacity(tint_albedo(look.line, lighting), 0.55f));
                }
            };
            lay(material, 0.0, 0.0, frame.width, frame.height);
            const ThemeLight lighting = theme_light();
            for (const SurfacePatch& patch : place_patches(shell, surface))
            {
                lay(patch.material, patch.left, patch.bottom, patch.width, patch.height);
                const std::array<Point3, 4> corners = {
                    frame.at(patch.left, patch.bottom),
                    frame.at(patch.left + patch.width, patch.bottom),
                    frame.at(patch.left + patch.width, patch.bottom + patch.height),
                    frame.at(patch.left, patch.bottom + patch.height)};
                for (std::size_t corner = 0; corner < corners.size(); ++corner)
                {
                    painter.line(corners[corner], corners[(corner + 1) % corners.size()],
                                 with_opacity(lighting.shadow, 0.51f), joints ? 1.6f : 1.0f);
                }
            }
        }

        /// @brief Returns the slab behind one face, for the thickness seen at its cut edges.
        SceneBox slab_behind(Surface surface, const SushiDSP::room::Vec3& size)
        {
            const double x = 0.5 * size.x;
            const double y = 0.5 * size.y;
            const double z = 0.5 * size.z;
            const double half = 0.5 * K_WALL;
            switch (surface)
            {
            case Surface::MinusX:
                return oriented_box({-half, y, z}, 0.0, K_WALL, size.y + 2.0 * K_WALL, size.z);
            case Surface::PlusX:
                return oriented_box({size.x + half, y, z}, 0.0, K_WALL, size.y + 2.0 * K_WALL,
                                    size.z);
            case Surface::MinusY:
                return oriented_box({x, -half, z}, 0.0, size.x + 2.0 * K_WALL, K_WALL, size.z);
            case Surface::PlusY:
                return oriented_box({x, size.y + half, z}, 0.0, size.x + 2.0 * K_WALL, K_WALL,
                                    size.z);
            default:
                return oriented_box({x, y, -half}, 0.0, size.x + 2.0 * K_WALL,
                                    size.y + 2.0 * K_WALL, K_WALL);
            }
        }
    } // namespace

    void paint_shell(ScenePainter& painter, const RoomScene& shell, bool joints)
    {
        const SushiDSP::room::Vec3& size = shell.dimensions;
        const Point3 eye = painter.eye();
        painter.draw({slab_behind(Surface::Floor, size), rgba(82, 82, 86)});
        paint_face(painter, shell, Surface::Floor, joints);
        const std::array<std::pair<Surface, bool>, 4> walls = {
            {{Surface::MinusX, eye.x > 0.0},
             {Surface::PlusX, eye.x < size.x},
             {Surface::MinusY, eye.y > 0.0},
             {Surface::PlusY, eye.y < size.y}}};
        for (const std::pair<Surface, bool>& wall : walls)
        {
            if (wall.second)
            {
                painter.draw({slab_behind(wall.first, size), rgba(108, 108, 112)});
            }
        }
        for (const std::pair<Surface, bool>& wall : walls)
        {
            if (wall.second)
            {
                paint_face(painter, shell, wall.first, joints);
            }
        }
        const bool under_the_ceiling =
            eye.x > 0.0 && eye.x < size.x && eye.y > 0.0 && eye.y < size.y && eye.z < size.z;
        if (under_the_ceiling)
        {
            paint_face(painter, shell, Surface::Ceiling, joints);
        }
    }
} // namespace ui
