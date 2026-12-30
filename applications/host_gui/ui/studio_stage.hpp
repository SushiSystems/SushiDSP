/**************************************************************************/
/* studio_stage.hpp                                                       */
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
 * @file studio_stage.hpp
 * @brief Declares the rooms on show and the camera they are seen through.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/nodes/room/room_arrangement.hpp>

#include "room_shelf.hpp"
#include "ui/geometry.hpp"
#include "ui/scene_camera.hpp"
#include "ui/studio_plan.hpp"

namespace ui
{
    /// @brief Holds the rooms of the rig as this frame shows them, where they stand beside each
    /// other and the camera they are seen through.
    class StudioStage
    {
        public:
            /// @brief Builds a stage without rooms, the camera at its first angles.
            StudioStage();

            /// @brief Takes the rooms of this frame.
            /// @param only The one room to show, or nullopt for all.
            /// @param saved The saved rooms, whose names the rooms that equal them take.
            void show(std::vector<SushiDSP::Room::Arrangement> rooms,
                      std::optional<std::size_t> only, const std::vector<SavedRoom>& saved = {});

            /// @brief Fits the camera to the view. It aims again only when other rooms or another
            /// view are on show than the last time, and keeps how near someone zoomed.
            /// @param viewport The view, in pixels.
            /// @param free The part of it the rooms may fill, in pixels.
            void frame(const Rect& viewport, const Rect& free);

            /// @brief Turns the camera back to its first angles; the next frame() aims it again.
            void turn_back();

            /// @brief Reads every room of the rig.
            const std::vector<SushiDSP::Room::Arrangement>& rooms() const noexcept;

            /// @brief Reads where the rooms on show stand.
            const StudioPlan& plan() const noexcept;

            /// @brief Finds where a room stands, or nullptr for one not on show.
            const StudioPlan::Place* place_of(std::size_t room) const noexcept;

            /// @brief Returns the camera over the whole floor.
            SceneCamera& camera() noexcept;

            /// @brief Returns the camera over the whole floor, for a reader.
            const SceneCamera& camera() const noexcept;

            /// @brief Returns the camera as one room sees it.
            SceneCamera camera_at(const StudioPlan::Place& place) const;

            /// @brief Names a room: the shipped or the saved room it is, or a room of its own.
            /// @pre room is below the count of rooms().
            const std::string& name_of(std::size_t room) const;

        private:
            std::vector<SushiDSP::Room::Arrangement> rooms_;
            std::vector<std::string> names_;
            StudioPlan plan_;
            SceneCamera camera_;
            double framed_reach_ = 0.0;
            double framed_x_ = -1.0;
            Vec2 framed_size_{0.0f, 0.0f};
            double framed_distance_ = 1.0;
    };
} // namespace ui
