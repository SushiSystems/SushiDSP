/**************************************************************************/
/* studio_stage.cpp                                                       */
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
 * @file studio_stage.cpp
 * @brief Implements the rooms on show and their camera.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/studio_stage.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include <SushiDSP/nodes/room/room_preset.hpp>

namespace ui
{
    namespace
    {
        /// @brief Holds the camera's first angles and its opening, in radians.
        constexpr double K_AZIMUTH = -0.92;
        constexpr double K_ELEVATION = 0.52;
        constexpr double K_FIELD_OF_VIEW = 0.72;

        /// @brief Holds how much a room's reach or place may differ and still count as the same.
        constexpr double K_SAME_M = 1.0e-9;

        /// @brief Names a shell: the shipped room it is, the saved one, or a room of its own.
        std::string name_for(const SushiDSP::room::RoomScene& shell,
                             const std::vector<SavedRoom>& saved)
        {
            SushiDSP::room::RoomKind kind{};
            if (SushiDSP::room::room_kind_of(shell, kind))
            {
                return SushiDSP::room::room_preset(kind).name;
            }
            const SavedRoom* const own = saved_room_of(saved, shell);
            return own != nullptr ? own->name : "Own room";
        }
    } // namespace

    StudioStage::StudioStage()
    {
        camera_.set_field_of_view(K_FIELD_OF_VIEW);
        turn_back();
    }

    void StudioStage::show(std::vector<SushiDSP::Room::Arrangement> rooms,
                           std::optional<std::size_t> only, const std::vector<SavedRoom>& saved)
    {
        rooms_ = std::move(rooms);
        names_.clear();
        for (const SushiDSP::Room::Arrangement& room : rooms_)
        {
            names_.push_back(name_for(room.shell(), saved));
        }
        plan_ = plan_studio(rooms_, only);
    }

    void StudioStage::frame(const Rect& viewport, const Rect& free)
    {
        const Vec2 size{viewport.w, viewport.h};
        camera_.set_viewport(Vec2{viewport.x, viewport.y}, size);
        if (std::fabs(plan_.reach_m - framed_reach_) < K_SAME_M &&
            std::fabs(plan_.centre.x - framed_x_) < K_SAME_M && size.x == framed_size_.x &&
            size.y == framed_size_.y)
        {
            return;
        }
        const double zoom = framed_reach_ <= 0.0 ? 1.0 : camera_.distance() / framed_distance_;
        camera_ = framed(plan_, camera_, free);
        framed_distance_ = camera_.distance();
        camera_.look_at(camera_.target(), zoom * framed_distance_);
        framed_reach_ = plan_.reach_m;
        framed_x_ = plan_.centre.x;
        framed_size_ = size;
    }

    void StudioStage::turn_back()
    {
        camera_.set_angles(K_AZIMUTH, K_ELEVATION);
        framed_reach_ = 0.0;
    }

    const std::vector<SushiDSP::Room::Arrangement>& StudioStage::rooms() const noexcept
    {
        return rooms_;
    }

    const StudioPlan& StudioStage::plan() const noexcept
    {
        return plan_;
    }

    const StudioPlan::Place* StudioStage::place_of(std::size_t room) const noexcept
    {
        const auto found = std::find_if(plan_.places.begin(), plan_.places.end(),
                                        [room](const StudioPlan::Place& place)
                                        {
                                            return place.room == room;
                                        });
        return found != plan_.places.end() ? &*found : nullptr;
    }

    SceneCamera& StudioStage::camera() noexcept
    {
        return camera_;
    }

    const SceneCamera& StudioStage::camera() const noexcept
    {
        return camera_;
    }

    SceneCamera StudioStage::camera_at(const StudioPlan::Place& place) const
    {
        return camera_.seen_from(place.origin);
    }

    const std::string& StudioStage::name_of(std::size_t room) const
    {
        return names_[room];
    }
} // namespace ui
