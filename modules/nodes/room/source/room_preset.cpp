/**************************************************************************/
/* room_preset.cpp                                                        */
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
 * @file room_preset.cpp
 * @brief Holds the shipped rooms: their sizes, finishes, coverings and furnishings.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/room/README.md
 */

#include <SushiDSP/nodes/room/room_preset.hpp>

#include <array>

#include <SushiDSP/nodes/room/room_arrangement.hpp>
#include <SushiDSP/nodes/room/starter_scene.hpp>

namespace SushiDSP::room
{
    namespace
    {
        /// @brief Appends a patch to a scene that has room for it.
        void cover(RoomScene& scene, Surface surface, MaterialId material, double area_m2)
        {
            scene.patches[scene.patch_count] = {surface, material, area_m2};
            ++scene.patch_count;
        }

        /// @brief Appends a furnishing that absorbs evenly over the room.
        void furnish(RoomScene& scene, FurnitureId item, double quantity)
        {
            scene.furnishings[scene.furnishing_count] = {item, quantity};
            ++scene.furnishing_count;
        }

        /// @brief Appends one furnishing standing at a place on the floor.
        void stand(RoomScene& scene, FurnitureId item, double x_m, double y_m, double yaw_rad)
        {
            scene.furnishings[scene.furnishing_count] = {item, 1.0, true, x_m, y_m, yaw_rad};
            ++scene.furnishing_count;
        }

        /// @brief Holds a quarter turn, the yaw of a box that stands along a side wall.
        constexpr double K_QUARTER_TURN_RAD = 1.57079632679489661923;

        /// @brief Holds a half turn, the yaw of a box that faces the other way.
        constexpr double K_HALF_TURN_RAD = 2.0 * K_QUARTER_TURN_RAD;

        /// @brief Builds the garage: painted block, bare concrete, a wooden gate.
        RoomScene garage()
        {
            RoomScene scene;
            scene.dimensions = {6.2, 3.6, 2.5};
            scene.surfaces = {MaterialId::ConcreteBlockPainted, MaterialId::ConcreteBlockPainted,
                              MaterialId::ConcreteBlockPainted, MaterialId::ConcreteBlockPainted,
                              MaterialId::ConcreteUnpainted,    MaterialId::ConcreteUnpainted};
            cover(scene, Surface::PlusX, MaterialId::WoodPanel, 5.4);
            cover(scene, Surface::MinusY, MaterialId::WoodenDoor, 1.9);
            stand(scene, FurnitureId::BookcaseFilled, 3.4, 3.4, K_HALF_TURN_RAD);
            stand(scene, FurnitureId::BookcaseFilled, 4.3, 3.4, K_HALF_TURN_RAD);
            stand(scene, FurnitureId::Desk, 5.3, 3.2, K_HALF_TURN_RAD);
            scene.built_room_loss = true;
            scene.source_position = {0.5, 1.8, 0.5};
            scene.listener_position = {3.4, 1.8, 1.6};
            scene.listener_yaw_rad = K_HALF_TURN_RAD;
            return scene;
        }

        /// @brief Builds the bathroom: glazed tile on every face but the ceiling.
        RoomScene bathroom()
        {
            RoomScene scene;
            scene.dimensions = {2.7, 2.0, 2.4};
            scene.surfaces = {MaterialId::CeramicTile, MaterialId::CeramicTile,
                              MaterialId::CeramicTile, MaterialId::CeramicTile,
                              MaterialId::CeramicTile, MaterialId::PlasterOnMasonryPainted};
            cover(scene, Surface::MinusX, MaterialId::WoodenDoor, 1.7);
            cover(scene, Surface::PlusX, MaterialId::WindowDoubleGlazed, 0.5);
            cover(scene, Surface::PlusY, MaterialId::CurtainLight, 2.0);
            scene.built_room_loss = true;
            scene.source_position = {0.5, 1.0, 0.5};
            scene.listener_position = {2.1, 1.0, 1.6};
            scene.listener_yaw_rad = K_HALF_TURN_RAD;
            return scene;
        }

        /// @brief Builds the rehearsal room: carpet, a curtain, a sofa and a band.
        RoomScene rehearsal_room()
        {
            RoomScene scene;
            scene.dimensions = {5.2, 4.2, 2.6};
            scene.surfaces = {MaterialId::ConcreteBlockPainted,  MaterialId::ConcreteBlockPainted,
                              MaterialId::ConcreteBlockPainted,  MaterialId::ConcreteBlockPainted,
                              MaterialId::HeavyCarpetOnConcrete, MaterialId::GypsumBoardOnStuds};
            cover(scene, Surface::MinusY, MaterialId::CurtainHeavyVelour, 7.0);
            cover(scene, Surface::MinusX, MaterialId::WoodenDoor, 1.9);
            stand(scene, FurnitureId::SofaTwoSeat, 4.7, 2.1, K_QUARTER_TURN_RAD);
            stand(scene, FurnitureId::Person, 2.6, 0.8, 0.0);
            stand(scene, FurnitureId::Person, 3.0, 3.4, 0.0);
            stand(scene, FurnitureId::Person, 1.6, 3.5, 0.0);
            scene.built_room_loss = true;
            scene.source_position = {0.5, 2.1, 0.5};
            scene.listener_position = {3.2, 2.1, 1.6};
            scene.listener_yaw_rad = K_HALF_TURN_RAD;
            return scene;
        }

        /// @brief Builds the studio's live room: wood, heavy curtains and a rug.
        RoomScene studio()
        {
            RoomScene scene;
            scene.dimensions = {7.2, 5.4, 3.1};
            scene.surfaces = {MaterialId::WoodPanel,          MaterialId::WoodPanel,
                              MaterialId::GypsumBoardOnStuds, MaterialId::GypsumBoardOnStuds,
                              MaterialId::ParquetOnConcrete,  MaterialId::GypsumBoardOnStuds};
            cover(scene, Surface::MinusX, MaterialId::CurtainHeavyVelour, 9.0);
            cover(scene, Surface::MinusY, MaterialId::CurtainHeavyVelour, 12.0);
            cover(scene, Surface::PlusY, MaterialId::CurtainHeavyVelour, 12.0);
            cover(scene, Surface::Floor, MaterialId::HeavyCarpetOnConcrete, 16.0);
            stand(scene, FurnitureId::SofaTwoSeat, 6.6, 2.7, K_QUARTER_TURN_RAD);
            stand(scene, FurnitureId::ChairUpholstered, 5.2, 1.0, 0.0);
            stand(scene, FurnitureId::ChairUpholstered, 5.2, 4.4, 0.0);
            scene.built_room_loss = true;
            scene.source_position = {1.2, 2.7, 0.5};
            scene.listener_position = {4.2, 2.7, 1.3};
            scene.listener_yaw_rad = K_HALF_TURN_RAD;
            return scene;
        }

        /// @brief Builds the club: a curtained stage end and a crowd on a wooden floor.
        RoomScene club()
        {
            RoomScene scene;
            scene.dimensions = {15.0, 9.5, 4.2};
            scene.surfaces = {MaterialId::ConcreteBlockPainted, MaterialId::PlasterOnMasonryPainted,
                              MaterialId::ConcreteBlockPainted, MaterialId::ConcreteBlockPainted,
                              MaterialId::ParquetOnConcrete,    MaterialId::GypsumBoardOnStuds};
            cover(scene, Surface::MinusX, MaterialId::CurtainHeavyVelour, 26.0);
            cover(scene, Surface::PlusY, MaterialId::CurtainHeavyVelour, 12.0);
            furnish(scene, FurnitureId::Person, 110.0);
            furnish(scene, FurnitureId::ChairUpholstered, 24.0);
            scene.built_room_loss = true;
            scene.source_position = {1.2, 4.75, 1.1};
            scene.listener_position = {6.2, 4.75, 1.7};
            scene.listener_yaw_rad = K_HALF_TURN_RAD;
            return scene;
        }

        /// @brief Builds the concert hall: a plastered shoebox with a wooden stage end, a curtained
        /// back wall, 700 seats and 600 people.
        RoomScene concert_hall()
        {
            RoomScene scene;
            scene.dimensions = {36.0, 20.0, 11.8};
            scene.surfaces.fill(MaterialId::PlasterOnMasonryPainted);
            scene.surfaces[static_cast<std::size_t>(Surface::MinusX)] = MaterialId::WoodPanel;
            scene.surfaces[static_cast<std::size_t>(Surface::Floor)] =
                MaterialId::ParquetOnConcrete;
            cover(scene, Surface::MinusY, MaterialId::WoodPanel, 60.0);
            cover(scene, Surface::PlusY, MaterialId::WoodPanel, 60.0);
            cover(scene, Surface::PlusX, MaterialId::CurtainHeavyVelour, 160.0);
            furnish(scene, FurnitureId::ChairUpholstered, 700.0);
            furnish(scene, FurnitureId::Person, 600.0);
            scene.scattering = {Scattering::Textured, Scattering::Textured, Scattering::Textured,
                                Scattering::Textured, Scattering::Textured, Scattering::Textured};
            scene.built_room_loss = true;
            scene.source_position = {4.0, 10.0, 1.4};
            scene.listener_position = {14.0, 10.0, 1.3};
            scene.listener_yaw_rad = K_HALF_TURN_RAD;
            return scene;
        }

        /// @brief Holds the shipped rooms, ordered as RoomKind.
        constexpr std::array<RoomPreset, K_ROOM_KIND_COUNT> K_PRESETS = {
            RoomPreset{"Living room", "Plaster, parquet, a rug, a bed and a wardrobe",
                       &starter_scene},
            RoomPreset{"Garage", "Painted block, bare concrete, a wooden gate", &garage},
            RoomPreset{"Bathroom", "Glazed tile, a small window, a shower curtain", &bathroom},
            RoomPreset{"Rehearsal room", "Carpet, one curtained wall, a sofa and a band",
                       &rehearsal_room},
            RoomPreset{"Studio", "Wood, heavy curtains and a rug", &studio},
            RoomPreset{"Club", "A curtained stage end and a crowd of 110", &club},
            RoomPreset{"Concert hall", "A plastered shoebox, 700 seats and 600 people",
                       &concert_hall}};
    } // namespace

    const RoomPreset& room_preset(RoomKind kind) noexcept
    {
        const auto index = static_cast<std::size_t>(kind);
        return K_PRESETS[index < K_ROOM_KIND_COUNT ? index : 0u];
    }

    bool room_kind_of(const RoomScene& shell, RoomKind& kind)
    {
        for (std::size_t index = 0; index < K_ROOM_KIND_COUNT; ++index)
        {
            RoomScene shipped = K_PRESETS[index].scene();
            shipped.cabinet = shell.cabinet;
            if (Room::shells_equal(shipped, shell))
            {
                kind = static_cast<RoomKind>(index);
                return true;
            }
        }
        return false;
    }
} // namespace SushiDSP::room
