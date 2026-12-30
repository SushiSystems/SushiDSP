/**************************************************************************/
/* surface_layout.cpp                                                     */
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
 * @file surface_layout.cpp
 * @brief Implements the room's faces, the places of the patches and the materials' looks.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/surface_layout.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>

#include "ui/enum_table.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::room::MaterialId;
        using SushiDSP::room::Surface;

        /// @brief Bounds the joints of one direction.
        constexpr double K_MAX_JOINTS = 50.0;

        /// @brief Holds how high a door is, in metres.
        constexpr double K_DOOR_HEIGHT = 2.05;

        /// @brief Holds the height a window's middle hangs at, in metres.
        constexpr double K_WINDOW_MIDDLE = 1.55;

        /// @brief Names how a patch stands on a wall.
        enum class PatchStand : std::uint8_t
        {
            Cover, /**< It covers the wall from the floor up. */
            Window, /**< It hangs at eye height. */
            Door   /**< It stands on the floor at a door's height. */
        };

        /// @brief Holds how one material is drawn.
        struct MaterialRow
        {
                MaterialId material; ///< Names the material.
                PatchStand stand;    ///< Holds how a patch of it stands on a wall.
                MaterialLook look;   ///< Holds its colors and its joints.
        };

        /// @brief Lists the materials in MaterialId order.
        constexpr MaterialRow K_MATERIALS[] = {
            {MaterialId::ConcreteUnpainted, PatchStand::Cover,
             {rgba(132, 128, 122), rgba(98, 94, 90), 2.0, 2.0, false}},
            {MaterialId::ConcreteBlockPainted, PatchStand::Cover,
             {rgba(178, 172, 158), rgba(146, 140, 126), 0.40, 0.20, true}},
            {MaterialId::GypsumBoardOnStuds, PatchStand::Cover,
             {rgba(198, 186, 168), rgba(180, 168, 150), 1.20, 0.0, false}},
            {MaterialId::HeavyCarpetOnConcrete, PatchStand::Cover,
             {rgba(116, 42, 36), rgba(98, 34, 30), 0.0, 0.0, false}},
            {MaterialId::GlassWindow, PatchStand::Window,
             {rgba(134, 170, 190), rgba(214, 206, 190), 0.8, 0.0, false}},
            {MaterialId::OpenDoorway, PatchStand::Door,
             {rgba(22, 17, 15), rgba(22, 17, 15), 0.0, 0.0, false}},
            {MaterialId::PlasterOnMasonryPainted, PatchStand::Cover,
             {rgba(212, 198, 174), rgba(212, 198, 174), 0.0, 0.0, false}},
            {MaterialId::CeramicTile, PatchStand::Cover,
             {rgba(196, 208, 204), rgba(156, 170, 168), 0.20, 0.20, false}},
            {MaterialId::ParquetOnConcrete, PatchStand::Cover,
             {rgba(166, 112, 66), rgba(130, 84, 48), 1.20, 0.14, true}},
            {MaterialId::WoodPanel, PatchStand::Cover,
             {rgba(138, 88, 52), rgba(106, 64, 36), 0.30, 0.0, false}},
            {MaterialId::WindowDoubleGlazed, PatchStand::Window,
             {rgba(148, 184, 204), rgba(226, 218, 202), 0.7, 0.0, false}},
            {MaterialId::WoodenDoor, PatchStand::Door,
             {rgba(104, 64, 38), rgba(74, 44, 26), 0.42, 0.0, false}},
            {MaterialId::ThinCarpetOnConcrete, PatchStand::Cover,
             {rgba(94, 88, 96), rgba(94, 88, 96), 0.0, 0.0, false}},
            {MaterialId::CurtainHeavyVelour, PatchStand::Cover,
             {rgba(104, 28, 36), rgba(74, 18, 26), 0.22, 0.0, false}},
            {MaterialId::CurtainLight, PatchStand::Cover,
             {rgba(206, 194, 174), rgba(176, 164, 146), 0.24, 0.0, false}},
        };

        static_assert(is_in_enum_order(K_MATERIALS, &MaterialRow::material) &&
                          std::size(K_MATERIALS) == SushiDSP::room::K_MATERIAL_COUNT,
                      "every material has one row, in the enum's order");

        /// @brief Returns the row of a material; the first one for a number out of range.
        const MaterialRow& row_of(MaterialId material) noexcept
        {
            const std::size_t index = static_cast<std::size_t>(material);
            return K_MATERIALS[index < std::size(K_MATERIALS) ? index : 0u];
        }

        /// @brief Shapes one patch for its face, its left edge still at 0.
        SurfacePatch shape_patch(const SushiDSP::room::RoomScene::Patch& patch,
                                 const SurfaceFrame& frame, bool level)
        {
            SurfacePatch shape;
            shape.material = patch.material;
            const PatchStand stand = row_of(patch.material).stand;
            if (level)
            {
                shape.width = std::sqrt(patch.area_m2 * frame.width / frame.height);
                shape.height = patch.area_m2 / shape.width;
                shape.bottom = 0.5 * (frame.height - std::min(shape.height, frame.height));
            }
            else if (stand == PatchStand::Window)
            {
                shape.height = std::min(std::sqrt(patch.area_m2 / 1.4), 0.7 * frame.height);
                shape.width = patch.area_m2 / shape.height;
                shape.bottom = std::clamp(K_WINDOW_MIDDLE - 0.5 * shape.height, 0.1,
                                          std::max(0.1, 0.95 * frame.height - shape.height));
            }
            else
            {
                const double least = stand == PatchStand::Door ? K_DOOR_HEIGHT : 0.88 * frame.height;
                shape.height = std::min(std::max(least, patch.area_m2 / (0.96 * frame.width)),
                                        0.98 * frame.height);
                shape.width = patch.area_m2 / shape.height;
            }
            shape.width = std::min(shape.width, frame.width);
            shape.height = std::min(shape.height, frame.height);
            return shape;
        }
    } // namespace

    Point3 SurfaceFrame::at(double along, double upward) const noexcept
    {
        return Point3{origin.x + across.x * along + up.x * upward,
                      origin.y + across.y * along + up.y * upward,
                      origin.z + across.z * along + up.z * upward};
    }

    SurfaceFrame surface_frame(Surface surface, const SushiDSP::room::Vec3& dimensions) noexcept
    {
        const double x = dimensions.x;
        const double y = dimensions.y;
        const double z = dimensions.z;
        switch (surface)
        {
        case Surface::MinusX:
            return {{0.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}, {1.0, 0.0, 0.0}, y, z};
        case Surface::PlusX:
            return {{x, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}, {-1.0, 0.0, 0.0}, y, z};
        case Surface::MinusY:
            return {{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}, {0.0, 0.0, 1.0}, {0.0, 1.0, 0.0}, x, z};
        case Surface::PlusY:
            return {{0.0, y, 0.0}, {1.0, 0.0, 0.0}, {0.0, 0.0, 1.0}, {0.0, -1.0, 0.0}, x, z};
        case Surface::Ceiling:
            return {{0.0, 0.0, z}, {1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, -1.0}, x, y};
        case Surface::Floor:
            break;
        }
        return {{0.0, 0.0, 0.0}, {1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}, {0.0, 0.0, 1.0}, x, y};
    }

    std::vector<SurfacePatch> place_patches(const SushiDSP::room::RoomScene& shell,
                                            Surface surface)
    {
        const SurfaceFrame frame = surface_frame(surface, shell.dimensions);
        const bool level = surface == Surface::Floor || surface == Surface::Ceiling;
        std::vector<SurfacePatch> patches;
        double taken = 0.0;
        for (std::uint32_t index = 0; index < shell.patch_count; ++index)
        {
            if (shell.patches[index].surface == surface && shell.patches[index].area_m2 > 0.0)
            {
                patches.push_back(shape_patch(shell.patches[index], frame, level));
                taken += patches.back().width;
            }
        }
        const double shrink = taken > frame.width ? frame.width / taken : 1.0;
        const double gap = std::max(0.0, frame.width - taken) /
                           static_cast<double>(patches.size() + 1);
        double left = gap;
        for (SurfacePatch& patch : patches)
        {
            patch.width *= shrink;
            patch.left = left;
            left += patch.width + gap;
        }
        return patches;
    }

    const MaterialLook& material_look(MaterialId material) noexcept
    {
        return row_of(material).look;
    }

    std::vector<std::pair<Vec2, Vec2>> joints_of(const MaterialLook& look, double width,
                                                 double height)
    {
        const auto widened = [](double step, double span)
        {
            double wide = step;
            while (wide > 0.0 && span / wide > K_MAX_JOINTS)
            {
                wide *= 2.0;
            }
            return wide;
        };
        const auto joint = [](double x0, double y0, double x1, double y1)
        {
            return std::pair<Vec2, Vec2>{
                Vec2{static_cast<float>(x0), static_cast<float>(y0)},
                Vec2{static_cast<float>(x1), static_cast<float>(y1)}};
        };
        const double step_x = widened(look.step_x, width);
        const double step_y = widened(look.step_y, height);
        std::vector<std::pair<Vec2, Vec2>> joints;
        for (double y = step_y; step_y > 0.0 && y < height - 1.0e-6; y += step_y)
        {
            joints.push_back(joint(0.0, y, width, y));
        }
        if (step_x <= 0.0)
        {
            return joints;
        }
        if (!look.staggered || step_y <= 0.0)
        {
            for (double x = step_x; x < width - 1.0e-6; x += step_x)
            {
                joints.push_back(joint(x, 0.0, x, height));
            }
            return joints;
        }
        int row = 0;
        for (double y = 0.0; y < height - 1.0e-6; y += step_y, ++row)
        {
            const double first = row % 2 == 0 ? step_x : 0.5 * step_x;
            for (double x = first; x < width - 1.0e-6; x += step_x)
            {
                joints.push_back(joint(x, y, x, std::min(y + step_y, height)));
            }
        }
        return joints;
    }
} // namespace ui
