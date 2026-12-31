/**************************************************************************/
/* studio_flight.cpp                                                      */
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
 * @file studio_flight.cpp
 * @brief Implements how the pointer and the keys move the camera of the rooms.
 * @author Mustafa Garip
 */

#include "ui/studio_flight.hpp"

#include <algorithm>

namespace ui
{
    namespace
    {
        /// @brief Holds how far one pixel of a drag turns the camera, in radians.
        constexpr double K_LOOK_PER_PIXEL = 0.004;
        constexpr double K_ORBIT_PER_PIXEL = 0.007;

        /// @brief Holds how much one wheel notch changes the camera's distance.
        constexpr double K_ZOOM_PER_NOTCH = 0.1;

        /// @brief Holds how fast the keys move the camera, in metres a second.
        constexpr double K_SPEED = 3.0;
        constexpr double K_FAST = 3.0;

        /// @brief Bounds the time one frame moves the camera for, in seconds.
        constexpr double K_LONGEST_FRAME = 0.1;

        /// @brief Holds the lowest the camera stands, in metres.
        constexpr double K_LOWEST_EYE = 0.1;
    } // namespace

    void fly(SceneCamera& camera, const StudioFlight& flight) noexcept
    {
        const auto x = static_cast<double>(flight.moved.x);
        const auto y = static_cast<double>(flight.moved.y);
        switch (flight.drag)
        {
        case CameraDrag::Look:
            camera.look_round(-x * K_LOOK_PER_PIXEL, y * K_LOOK_PER_PIXEL);
            break;
        case CameraDrag::Orbit:
            camera.orbit(-x * K_ORBIT_PER_PIXEL, y * K_ORBIT_PER_PIXEL);
            break;
        case CameraDrag::Pan:
            camera.pan(flight.moved);
            break;
        case CameraDrag::None:
            break;
        }
        if (flight.wheel != 0.0f)
        {
            camera.zoom(1.0 - static_cast<double>(flight.wheel) * K_ZOOM_PER_NOTCH);
        }
        const double way = K_SPEED * (flight.is_fast ? K_FAST : 1.0) *
                           std::min(static_cast<double>(flight.seconds), K_LONGEST_FRAME);
        camera.move({way * flight.keys.x, way * flight.keys.y, way * flight.keys.z});
        camera.move({0.0, 0.0, std::max(0.0, K_LOWEST_EYE - camera.view().eye().z)});
    }
} // namespace ui
