/**************************************************************************/
/* stage_limits.hpp                                                       */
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
 * @file stage_limits.hpp
 * @brief The bounds the room's stages size their rings from.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cmath>
#include <cstdint>

#include <SushiDSP/nodes/room/image_source_solver.hpp>
#include <SushiDSP/nodes/room/room_scene.hpp>

namespace SushiDSP::Room
{
    /// @brief Holds the reflection order every pair's set is solved to.
    inline constexpr std::uint32_t K_IMAGE_ORDER = 4;

    /// @brief Holds the frames the direct path's ring keeps past the longest tap for the far
    /// ear's ITD, 2.7 ms at 48 kHz against Woodworth's 0.66 ms.
    inline constexpr std::uint32_t K_ITD_MARGIN_FRAMES = 128;

    /// @brief Holds the square of the longest straight path a room allows: the diagonal of the
    /// longest, widest box whose third side is at its own bound.
    inline constexpr double K_LONGEST_PATH_SQUARED_M2 =
        2.0 * room::RoomScene::K_MAX_DIMENSION * room::RoomScene::K_MAX_DIMENSION +
        room::RoomScene::K_MAX_SHORTEST_DIMENSION * room::RoomScene::K_MAX_SHORTEST_DIMENSION;

    static_assert((K_IMAGE_ORDER + 1u) * (K_IMAGE_ORDER + 1u) *
                          room::RoomScene::K_MAX_SHORTEST_DIMENSION *
                          room::RoomScene::K_MAX_SHORTEST_DIMENSION >=
                      K_LONGEST_PATH_SQUARED_M2,
                  "the direct sound across the longest room must fit the reflections' ring");

    /// @brief Returns the frames the longest crossover time the scene bounds allow takes at one
    /// rate: (order + 1) * K_MAX_SHORTEST_DIMENSION / c, 8397 at 48 kHz.
    /// @param sample_rate The rate in hertz.
    /// @return The frame count, rounded up.
    inline std::uint32_t max_early_delay_frames(double sample_rate) noexcept
    {
        const double seconds = static_cast<double>(K_IMAGE_ORDER + 1u) *
                               room::RoomScene::K_MAX_SHORTEST_DIMENSION /
                               room::K_SPEED_OF_SOUND;
        return static_cast<std::uint32_t>(std::ceil(seconds * sample_rate));
    }
} // namespace SushiDSP::Room
