/**************************************************************************/
/* studio_hand.cpp                                                        */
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
 * @file studio_hand.cpp
 * @brief Implements the pointer over the studio.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/studio_hand.hpp"

#include <utility>

namespace ui
{
    namespace
    {
        /// @brief Holds how far one pixel of a drag turns the camera, in radians.
        constexpr double K_ORBIT_PER_PIXEL = 0.007;

        /// @brief Holds how much one wheel notch changes the camera's distance.
        constexpr double K_ZOOM_PER_NOTCH = 0.1;
    } // namespace

    const std::optional<StudioHand::Grip>& StudioHand::hovered() const noexcept
    {
        return hovered_;
    }

    std::optional<std::size_t> StudioHand::landing() const noexcept
    {
        return landing_;
    }

    std::optional<StudioHand::Grip> StudioHand::under(const StudioPointer& pointer,
                                                      const StudioStage& stage)
    {
        std::optional<Grip> found;
        double nearest = 0.0;
        for (const StudioPlan::Place& place : stage.plan().places)
        {
            const SceneCamera camera = stage.camera_at(place);
            const std::optional<SceneItem> item =
                item_under(camera, stage.rooms()[place.room], pointer.at, pointer.reach);
            const double depth = item.has_value() ? camera.view().depth_of(item->position) : 0.0;
            if (!item.has_value() || (found.has_value() && depth >= nearest))
            {
                continue;
            }
            found = Grip{place.room, *item, {}};
            nearest = depth;
            Point3 floor;
            if (camera.unproject_onto_plane(pointer.at, item->position.z, floor))
            {
                found->offset = {item->position.x - floor.x, item->position.y - floor.y, 0.0};
            }
        }
        return found;
    }

    void StudioHand::drag(const StudioPointer& pointer, const Surroundings& around)
    {
        const StudioPlan::Place* const place = around.stage.place_of(held_->room);
        if (place == nullptr)
        {
            held_.reset();
            return;
        }
        const SceneCamera camera = around.stage.camera_at(*place);
        const Point3 size{place->size.x, place->size.y, place->size.z};
        SceneItem& item = held_->item;
        if (pointer.raises && item.kind != SceneItemKind::Furnishing)
        {
            item.position = drag_height(camera, item, pointer.moved.y, size);
        }
        else if (pointer.turns)
        {
            item.yaw_rad = drag_turn(item, pointer.moved.x);
        }
        else
        {
            item.position = drag_across(camera, item, pointer.at, size, held_->offset);
        }
        SushiDSP::Room::Arrangement arrangement = around.stage.rooms()[held_->room];
        item = kept_inside(arrangement, item);
        place_item(arrangement, item);
        around.rooms.arrange_room(held_->room, arrangement);

        landing_.reset();
        Point3 floor;
        if (item.kind == SceneItemKind::Cabinet &&
            around.stage.camera().unproject_onto_plane(pointer.at, 0.0, floor))
        {
            const std::optional<std::size_t> over = room_at(around.stage.plan(), floor);
            landing_ = over != held_->room ? over : std::nullopt;
        }
    }

    void StudioHand::let_go(const StudioPointer& pointer, const Surroundings& around)
    {
        const Grip grip = *std::exchange(held_, std::nullopt);
        const std::optional<std::size_t> landing = std::exchange(landing_, std::nullopt);
        const std::optional<StageAddress> address =
            around.chain.topology().find(static_cast<SlotId>(grip.item.id));
        const StudioPlan::Place* const place =
            landing.has_value() ? around.stage.place_of(*landing) : nullptr;
        if (place == nullptr || !address.has_value() ||
            !around.rooms.move_cabinet(address->lane, *landing))
        {
            return;
        }
        // The room it left may have closed, which renumbers the others.
        const std::size_t room = around.chain.topology().cabinet_room(address->lane);
        around.selection.room = room;
        Point3 floor;
        if (around.stage.camera().unproject_onto_plane(pointer.at, 0.0, floor))
        {
            SushiDSP::Room::Arrangement arrangement = around.rooms.room(room);
            SceneItem item = grip.item;
            item.position = {floor.x - place->origin.x, floor.y - place->origin.y,
                             item.position.z};
            place_item(arrangement, item);
            keep_inside(arrangement);
            around.rooms.arrange_room(room, arrangement);
        }
    }

    void StudioHand::move_camera(const StudioPointer& pointer, SceneCamera& camera)
    {
        if (!pointer.slides)
        {
            camera.orbit(-static_cast<double>(pointer.moved.x) * K_ORBIT_PER_PIXEL,
                         static_cast<double>(pointer.moved.y) * K_ORBIT_PER_PIXEL);
            return;
        }
        const Vec2 last{pointer.at.x - pointer.moved.x, pointer.at.y - pointer.moved.y};
        const Point3 target = camera.target();
        Point3 before;
        Point3 now;
        if (camera.unproject_onto_plane(last, target.z, before) &&
            camera.unproject_onto_plane(pointer.at, target.z, now))
        {
            camera.look_at({target.x + before.x - now.x, target.y + before.y - now.y, target.z},
                           camera.distance());
        }
    }

    void StudioHand::work(const StudioPointer& pointer, const Surroundings& around)
    {
        if (!held_.has_value())
        {
            hovered_ = pointer.over ? under(pointer, around.stage) : std::nullopt;
        }
        if (pointer.pressed && hovered_.has_value())
        {
            held_ = hovered_;
            around.selection.room = hovered_->room;
            around.selection.item = hovered_->item;
            if (hovered_->item.kind == SceneItemKind::Cabinet)
            {
                around.chain.select(static_cast<SlotId>(hovered_->item.id));
            }
        }
        const bool moved = pointer.moved.x != 0.0f || pointer.moved.y != 0.0f;
        if (held_.has_value() && !pointer.down)
        {
            let_go(pointer, around);
        }
        else if (held_.has_value() && moved)
        {
            drag(pointer, around);
        }
        else if (!held_.has_value() && pointer.pulls && moved)
        {
            move_camera(pointer, around.stage.camera());
        }
        if (pointer.over && pointer.wheel != 0.0f)
        {
            around.stage.camera().zoom(1.0 - static_cast<double>(pointer.wheel) *
                                                 K_ZOOM_PER_NOTCH);
        }
    }
} // namespace ui
