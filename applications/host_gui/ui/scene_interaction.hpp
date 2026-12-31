/**************************************************************************/
/* scene_interaction.hpp                                                  */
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
 * @file scene_interaction.hpp
 * @brief Declares picking and dragging in the room scene, as arithmetic on a camera.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "ui/geometry.hpp"
#include "ui/scene_camera.hpp"
#include "ui/scene_solids.hpp"

namespace ui
{
    /// @brief What one marker of the room scene stands for.
    enum class SceneItemKind : std::uint8_t
    {
        Cabinet,
        Microphone,
        Listener,
        Furnishing
    };

    /// @brief One thing placed in the room, as the scene draws and moves it.
    struct SceneItem
    {
            SceneItemKind kind = SceneItemKind::Listener; ///< What the marker stands for.
            std::uint64_t id = 0;   ///< Its identity; a furnishing's index; 0 for the listener.
            Point3 position{};      ///< Where it stands, in metres.
            double yaw_rad = 0.0;   ///< Which way it faces, zero facing +x.
    };

    /// @brief Holds how far inside the walls a moved item is kept, in metres.
    inline constexpr double K_SCENE_WALL_MARGIN = 0.05;

    /// @brief Holds how far one pixel of a turning drag turns an item, in radians.
    inline constexpr double K_SCENE_TURN_PER_PIXEL = 0.01;

    /// @brief Reports whether two items are the same thing, wherever each stands.
    bool is_same(const SceneItem& left, const SceneItem& right) noexcept;

    /// @brief Returns the radius of the ring that marks an item on the floor, in metres.
    double ring_radius(SceneItemKind kind) noexcept;

    /// @brief Returns the tip of the arrow on an item's ring, which points where the item faces.
    /// Someone turns the item by it.
    Point3 turning_tip(const SceneItem& item) noexcept;

    /// @brief Finds the item under a screen point: the one whose marker is nearest on the screen,
    /// within a radius, and nearer the camera when two markers are equally close.
    /// @param camera The camera the scene is drawn through.
    /// @param items The items in the scene.
    /// @param pointer The screen point.
    /// @param radius_pixels How far from a marker's centre a point still picks it.
    /// @return The item's index, or nullopt when no marker is that close.
    std::optional<std::size_t> pick_item(const SceneCamera& camera,
                                         const std::vector<SceneItem>& items, Vec2 pointer,
                                         float radius_pixels);

    /// @brief Lists everything in a room that can be moved: the cabinets, the microphones, the
    /// listener and the furnishings that have a place.
    std::vector<SceneItem> scene_items(const SushiDSP::Room::Arrangement& arrangement);

    /// @brief Writes an item's position and turn back into the arrangement it came from.
    void place_item(SushiDSP::Room::Arrangement& arrangement, const SceneItem& item);

    /// @brief Returns an item moved so that its whole body is inside the walls.
    /// @param item The item, whose own place and turn count, not those the arrangement holds.
    /// @return The item; one larger than the room stands in its middle.
    SceneItem kept_inside(const SushiDSP::Room::Arrangement& arrangement, const SceneItem& item);

    /// @brief Reports whether a screen point lies on a box, and how far away the box is.
    /// @return The depth of the box's middle, or nullopt when the point is beside it.
    std::optional<double> depth_under(const SceneCamera& camera, const SceneBox& box, Vec2 pointer);

    /// @brief Finds the item someone points at. A microphone is taken within a radius of its
    /// capsule and wins over what stands behind it; anything else is taken anywhere on its box.
    /// @return The item, or nullopt when the point is on none.
    std::optional<SceneItem> item_under(const SceneCamera& camera,
                                        const SushiDSP::Room::Arrangement& arrangement,
                                        Vec2 pointer, float radius_pixels);

    /// @brief Moves an item across the room at its own height to the point under the pointer,
    /// kept inside the walls.
    /// @param camera The camera the scene is drawn through.
    /// @param item The item being dragged.
    /// @param pointer The screen point.
    /// @param dimensions The room's size, in metres.
    /// @param grip How far the item's position is from the point it was taken at.
    /// @return The item's new position; its old one when the pointer is over no part of the plane.
    Point3 drag_across(const SceneCamera& camera, const SceneItem& item, Vec2 pointer,
                       const Point3& dimensions, const Point3& grip = {});

    /// @brief Raises or lowers an item by a vertical drag, kept between the floor and the ceiling.
    /// @param camera The camera the scene is drawn through.
    /// @param item The item being dragged.
    /// @param pixels_down How far the pointer moved down the screen; negative is up.
    /// @param dimensions The room's size, in metres.
    /// @return The item's new position.
    Point3 drag_height(const SceneCamera& camera, const SceneItem& item, float pixels_down,
                       const Point3& dimensions);

    /// @brief Turns an item by a horizontal drag.
    /// @param item The item being turned.
    /// @param pixels_right How far the pointer moved to the right; negative is left.
    /// @return The item's new yaw, wrapped into (-pi, pi].
    double drag_turn(const SceneItem& item, float pixels_right);

    /// @brief Turns an item toward the floor under the pointer.
    /// @return The item's new yaw; its old one when the pointer is over no part of the floor.
    double turn_toward(const SceneCamera& camera, const SceneItem& item, Vec2 pointer);
} // namespace ui
