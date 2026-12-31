/**************************************************************************/
/* studio_flight.hpp                                                      */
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
 * @file studio_flight.hpp
 * @brief Declares how the pointer and the keys move the camera of the rooms.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>

#include "ui/geometry.hpp"
#include "ui/scene_camera.hpp"

namespace ui
{
    /// @brief Names what a drag does to the camera.
    enum class CameraDrag : std::uint8_t
    {
        None,
        Look,  /**< Looks round from where the camera stands. */
        Orbit, /**< Circles what the camera looks at. */
        Pan    /**< Moves the camera across its view. */
    };

    /// @brief Holds what was asked of the camera this frame.
    struct StudioFlight
    {
            CameraDrag drag = CameraDrag::None; ///< Names what the drag does.
            Vec2 moved{};                       ///< Holds how far the pointer moved, in pixels.
            float wheel = 0.0f;                 ///< Holds the notches, positive away from the hand.

            /// @brief Holds the keys held, each -1, 0 or 1: x to the right, y ahead, z up.
            Point3 keys{};

            bool is_fast = false; ///< Flies three times as fast.
            float seconds = 0.0f; ///< Holds how long the frame took.
    };

    /// @brief Moves the camera as asked. It stays above the floor.
    void fly(SceneCamera& camera, const StudioFlight& flight) noexcept;
} // namespace ui
