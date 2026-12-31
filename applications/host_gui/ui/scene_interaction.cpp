/**************************************************************************/
/* scene_interaction.cpp                                                  */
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
 * @file scene_interaction.cpp
 * @brief Implements picking and dragging in the room scene.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/scene_interaction.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include <SushiDSP/nodes/room/furniture.hpp>

namespace ui
{
    namespace
    {
        /// @brief Holds pi.
        constexpr double K_PI = 3.14159265358979323846;

        /// @brief Holds how much nearer in pixels a marker must be to win over one in front of it.
        constexpr float K_TIE_PIXELS = 0.5f;

        /// @brief Keeps one coordinate inside a wall pair, the margin off either wall.
        double inside(double value, double span) noexcept
        {
            const double low = K_SCENE_WALL_MARGIN;
            const double high = std::max(low, span - K_SCENE_WALL_MARGIN);
            return std::clamp(value, low, high);
        }

        /// @brief Returns a pose's position as a scene point.
        Point3 point_of(const SushiDSP::room::Vec3& position) noexcept
        {
            return Point3{position.x, position.y, position.z};
        }

        /// @brief Returns the pose an item stands in.
        SushiDSP::Room::Pose pose_of(const SceneItem& item) noexcept
        {
            return {{item.position.x, item.position.y, item.position.z}, item.yaw_rad};
        }

        /// @brief Returns the box an item is taken by, where the item stands.
        SceneBox box_of(const SushiDSP::Room::Arrangement& arrangement, const SceneItem& item)
        {
            if (item.kind == SceneItemKind::Cabinet)
            {
                return cabinet_box(pose_of(item), arrangement.find_source(item.id)->cabinet);
            }
            if (item.kind == SceneItemKind::Furnishing)
            {
                SushiDSP::room::RoomScene::Furnishing entry =
                    arrangement.shell().furnishings[item.id];
                entry.x_m = item.position.x;
                entry.y_m = item.position.y;
                entry.yaw_rad = item.yaw_rad;
                return furnishing_box(entry);
            }
            // A listener is a person whose ears are at the position's height.
            constexpr double K_WIDTH = 0.5;
            const double height = item.position.z / 0.93;
            return oriented_box({item.position.x, item.position.y, 0.5 * height}, item.yaw_rad,
                                K_WIDTH, K_WIDTH, height);
        }

        /// @brief Returns how far a box is moved along one axis to stand between two walls.
        /// @param axis The coordinate of a corner the walls bound.
        double step_inside(const SceneBox& box, double Point3::*axis, double span) noexcept
        {
            const auto [low, high] = std::minmax_element(box.begin(), box.end(),
                                                         [axis](const Point3& a, const Point3& b)
                                                         {
                                                             return a.*axis < b.*axis;
                                                         });
            const double from = (*low).*axis;
            const double to = (*high).*axis;
            if (to - from > span)
            {
                return 0.5 * (span - from - to);
            }
            return std::max(-from, std::min(0.0, span - to));
        }

        /// @brief Holds the height the marks on the floor are drawn at, in metres.
        constexpr double K_MARK_HEIGHT = 0.012;

        /// @brief Holds how far the arrow reaches past its ring, in metres.
        constexpr double K_ARROW = 0.28;
    } // namespace

    bool is_same(const SceneItem& left, const SceneItem& right) noexcept
    {
        return left.kind == right.kind && left.id == right.id;
    }

    double ring_radius(SceneItemKind kind) noexcept
    {
        switch (kind)
        {
        case SceneItemKind::Cabinet:
            return 0.62;
        case SceneItemKind::Furnishing:
            return 0.75;
        case SceneItemKind::Listener:
            return 0.42;
        case SceneItemKind::Microphone:
            break;
        }
        return 0.22;
    }

    Point3 turning_tip(const SceneItem& item) noexcept
    {
        const double reach = ring_radius(item.kind) + K_ARROW;
        return {item.position.x + reach * std::cos(item.yaw_rad),
                item.position.y + reach * std::sin(item.yaw_rad), K_MARK_HEIGHT};
    }

    std::optional<std::size_t> pick_item(const SceneCamera& camera,
                                         const std::vector<SceneItem>& items, Vec2 pointer,
                                         float radius_pixels)
    {
        std::optional<std::size_t> best;
        float best_distance = radius_pixels;
        double best_depth = 0.0;
        for (std::size_t index = 0; index < items.size(); ++index)
        {
            const SceneCamera::Projection at = camera.project(items[index].position);
            if (!at.visible)
            {
                continue;
            }
            const float dx = at.screen.x - pointer.x;
            const float dy = at.screen.y - pointer.y;
            const float distance = std::sqrt(dx * dx + dy * dy);
            if (distance > radius_pixels)
            {
                continue;
            }
            const bool closer = distance < best_distance - K_TIE_PIXELS;
            const bool tied_and_in_front =
                std::fabs(distance - best_distance) <= K_TIE_PIXELS && at.depth < best_depth;
            if (!best.has_value() || closer || tied_and_in_front)
            {
                best = index;
                best_distance = distance;
                best_depth = at.depth;
            }
        }
        return best;
    }

    std::vector<SceneItem> scene_items(const SushiDSP::Room::Arrangement& arrangement)
    {
        std::vector<SceneItem> items;
        for (const SushiDSP::Room::SourcePlacement& source : arrangement.sources())
        {
            items.push_back({SceneItemKind::Cabinet, source.id, point_of(source.pose.position),
                             source.pose.yaw_rad});
        }
        for (const SushiDSP::Room::MicrophonePlacement& microphone : arrangement.microphones())
        {
            items.push_back({SceneItemKind::Microphone, microphone.id,
                             point_of(microphone.pose.position), microphone.pose.yaw_rad});
        }
        items.push_back({SceneItemKind::Listener, 0u, point_of(arrangement.listener().position),
                         arrangement.listener().yaw_rad});
        const SushiDSP::room::RoomScene& shell = arrangement.shell();
        for (std::uint32_t index = 0; index < shell.furnishing_count; ++index)
        {
            const SushiDSP::room::RoomScene::Furnishing& entry = shell.furnishings[index];
            if (entry.placed)
            {
                const double height =
                    static_cast<double>(SushiDSP::room::furniture(entry.item).box_m[2]);
                items.push_back({SceneItemKind::Furnishing, index,
                                 Point3{entry.x_m, entry.y_m, 0.5 * height}, entry.yaw_rad});
            }
        }
        return items;
    }

    void place_item(SushiDSP::Room::Arrangement& arrangement, const SceneItem& item)
    {
        const SushiDSP::Room::Pose pose = pose_of(item);
        switch (item.kind)
        {
        case SceneItemKind::Cabinet:
            arrangement.move_source(item.id, pose);
            break;
        case SceneItemKind::Microphone:
            if (const SushiDSP::Room::MicrophonePlacement* held =
                    arrangement.find_microphone(item.id))
            {
                SushiDSP::Room::MicrophonePlacement moved = *held;
                moved.pose = pose;
                arrangement.update_microphone(moved);
            }
            break;
        case SceneItemKind::Listener:
            arrangement.set_listener(pose);
            break;
        case SceneItemKind::Furnishing:
        {
            SushiDSP::room::RoomScene shell = arrangement.shell();
            if (item.id < shell.furnishing_count)
            {
                SushiDSP::room::RoomScene::Furnishing& entry = shell.furnishings[item.id];
                entry.x_m = item.position.x;
                entry.y_m = item.position.y;
                entry.yaw_rad = item.yaw_rad;
                arrangement.set_shell(shell);
            }
            break;
        }
        }
    }

    SceneItem kept_inside(const SushiDSP::Room::Arrangement& arrangement, const SceneItem& item)
    {
        const SushiDSP::room::Vec3& size = arrangement.shell().dimensions;
        SceneItem kept = item;
        if (item.kind != SceneItemKind::Microphone)
        {
            const SceneBox box = box_of(arrangement, item);
            kept.position.x += step_inside(box, &Point3::x, size.x);
            kept.position.y += step_inside(box, &Point3::y, size.y);
            if (item.kind != SceneItemKind::Furnishing)
            {
                kept.position.z += step_inside(box, &Point3::z, size.z);
            }
        }
        kept.position.x = inside(kept.position.x, size.x);
        kept.position.y = inside(kept.position.y, size.y);
        if (item.kind != SceneItemKind::Furnishing)
        {
            kept.position.z = inside(kept.position.z, size.z);
        }
        return kept;
    }

    std::optional<double> depth_under(const SceneCamera& camera, const SceneBox& box, Vec2 pointer)
    {
        constexpr std::array<std::array<std::uint8_t, 4>, 6> K_SIDES = {{{0, 1, 2, 3},
                                                                         {4, 5, 6, 7},
                                                                         {0, 1, 5, 4},
                                                                         {1, 2, 6, 5},
                                                                         {2, 3, 7, 6},
                                                                         {3, 0, 4, 7}}};
        const SceneCamera::View view = camera.view();
        std::array<Vec2, 8> corners{};
        for (std::size_t corner = 0; corner < box.size(); ++corner)
        {
            const SceneCamera::Projection at = view.project(box[corner]);
            if (!at.visible)
            {
                return std::nullopt;
            }
            corners[corner] = at.screen;
        }
        for (const std::array<std::uint8_t, 4>& side : K_SIDES)
        {
            int turns = 0;
            for (std::size_t edge = 0; edge < side.size(); ++edge)
            {
                const Vec2 from = corners[side[edge]];
                const Vec2 to = corners[side[(edge + 1) % side.size()]];
                const float turn = (to.x - from.x) * (pointer.y - from.y) -
                                   (to.y - from.y) * (pointer.x - from.x);
                turns += turn >= 0.0f ? 1 : -1;
            }
            // A point inside a convex side is on the same hand of every edge.
            if (turns == 4 || turns == -4)
            {
                return view.depth_of(Point3{0.5 * (box[0].x + box[6].x),
                                            0.5 * (box[0].y + box[6].y),
                                            0.5 * (box[0].z + box[6].z)});
            }
        }
        return std::nullopt;
    }

    std::optional<SceneItem> item_under(const SceneCamera& camera,
                                        const SushiDSP::Room::Arrangement& arrangement,
                                        Vec2 pointer, float radius_pixels)
    {
        const std::vector<SceneItem> items = scene_items(arrangement);
        std::vector<SceneItem> microphones;
        std::optional<SceneItem> nearest;
        double nearest_depth = 0.0;
        for (const SceneItem& item : items)
        {
            if (item.kind == SceneItemKind::Microphone)
            {
                microphones.push_back(item);
                continue;
            }
            const std::optional<double> depth =
                depth_under(camera, box_of(arrangement, item), pointer);
            if (depth.has_value() && (!nearest.has_value() || *depth < nearest_depth))
            {
                nearest = item;
                nearest_depth = *depth;
            }
        }
        const std::optional<std::size_t> microphone =
            pick_item(camera, microphones, pointer, radius_pixels);
        return microphone.has_value() ? microphones[*microphone] : nearest;
    }

    Point3 drag_across(const SceneCamera& camera, const SceneItem& item, Vec2 pointer,
                       const Point3& dimensions, const Point3& grip)
    {
        Point3 under;
        if (!camera.unproject_onto_plane(pointer, item.position.z, under))
        {
            return item.position;
        }
        return Point3{inside(under.x + grip.x, dimensions.x),
                      inside(under.y + grip.y, dimensions.y), item.position.z};
    }

    Point3 drag_height(const SceneCamera& camera, const SceneItem& item, float pixels_down,
                       const Point3& dimensions)
    {
        const double metres =
            -static_cast<double>(pixels_down) * camera.metres_per_pixel(item.position);
        return Point3{item.position.x, item.position.y,
                      inside(item.position.z + metres, dimensions.z)};
    }

    double drag_turn(const SceneItem& item, float pixels_right)
    {
        double yaw = item.yaw_rad - static_cast<double>(pixels_right) * K_SCENE_TURN_PER_PIXEL;
        while (yaw > K_PI)
        {
            yaw -= 2.0 * K_PI;
        }
        while (yaw <= -K_PI)
        {
            yaw += 2.0 * K_PI;
        }
        return yaw;
    }

    double turn_toward(const SceneCamera& camera, const SceneItem& item, Vec2 pointer)
    {
        Point3 floor;
        if (!camera.unproject_onto_plane(pointer, K_MARK_HEIGHT, floor))
        {
            return item.yaw_rad;
        }
        return std::atan2(floor.y - item.position.y, floor.x - item.position.x);
    }
} // namespace ui
