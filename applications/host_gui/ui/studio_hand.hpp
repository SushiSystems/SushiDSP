/**************************************************************************/
/* studio_hand.hpp                                                        */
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
 * @file studio_hand.hpp
 * @brief Declares the pointer over the studio: it picks, moves and turns things and the camera.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>

#include "chain_edits.hpp"
#include "room_edits.hpp"
#include "ui/geometry.hpp"
#include "ui/scene_interaction.hpp"
#include "ui/studio_selection.hpp"
#include "ui/studio_stage.hpp"

namespace ui
{
    /// @brief Holds what the pointer and the keys did over the studio this frame.
    struct StudioPointer
    {
            Vec2 at{};            ///< Holds the pointer, in pixels.
            Vec2 moved{};         ///< Holds how far it moved since the last frame, in pixels.
            bool over = false;    ///< True while it is over the rooms.
            bool pressed = false; ///< True on the frame the left button went down over them.
            bool down = false;    ///< True while the left button is down.
            bool pulls = false;   ///< True while any button that went down over them is down.
            bool slides = false;  ///< True while that button is the right or the middle one.
            bool raises = false;  ///< True while Shift asks for a move in height.
            bool turns = false;   ///< True while Alt asks for a turn.
            float wheel = 0.0f;   ///< Holds the wheel's notches, positive away from the hand.
            float reach = 0.0f;   ///< Holds how far from a capsule it still takes it, in pixels.
    };

    /// @brief Picks, moves and turns what stands in the rooms, carries a cabinet from one room to
    /// another and moves the camera.
    class StudioHand
    {
        public:
            /// @brief Holds an item and the room it is in.
            struct Grip
            {
                    std::size_t room = 0; ///< Holds the room.
                    SceneItem item;       ///< Holds the item.
                    Point3 offset{};      ///< Holds the item's place from the point it is held at.
            };

            /// @brief Holds what the pointer works on.
            struct Surroundings
            {
                    StudioStage& stage;         ///< Holds the rooms on show and the camera.
                    StudioSelection& selection; ///< Holds what is selected.
                    RoomEdits& rooms;           ///< Holds the rooms.
                    ChainEdits& chain;          ///< Holds the chain, where cabinets are selected.
            };

            /// @brief Carries out what the pointer did.
            void work(const StudioPointer& pointer, const Surroundings& around);

            /// @brief Reads the item under the pointer.
            const std::optional<Grip>& hovered() const noexcept;

            /// @brief Reads the room a held cabinet would land in, when it is another one.
            std::optional<std::size_t> landing() const noexcept;

        private:
            /// @brief Finds the nearest item under the pointer in any room on show.
            static std::optional<Grip> under(const StudioPointer& pointer,
                                             const StudioStage& stage);

            /// @brief Moves the held item with the pointer.
            void drag(const StudioPointer& pointer, const Surroundings& around);

            /// @brief Puts a held cabinet down, in another room when it is over one.
            void let_go(const StudioPointer& pointer, const Surroundings& around);

            /// @brief Turns the camera, or slides it along the floor.
            static void move_camera(const StudioPointer& pointer, SceneCamera& camera);

            std::optional<Grip> held_;
            std::optional<Grip> hovered_;
            std::optional<std::size_t> landing_;
    };
} // namespace ui
