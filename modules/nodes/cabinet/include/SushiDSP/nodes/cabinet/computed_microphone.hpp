/**************************************************************************/
/* computed_microphone.hpp                                                */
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
 * @file computed_microphone.hpp
 * @brief Holds where a computed cabinet is listened to and with what.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>

namespace SushiDSP
{
    /// @brief Names what a capsule reacts to.
    enum class CapsuleKind : std::uint8_t
    {
        Pressure, /**< Hears every direction alike. */
        Cardioid, /**< Hears the front, half pressure and half gradient. */
        Gradient  /**< Hears front and back, a figure of eight. */
    };

    /// @brief Counts the kinds of capsule.
    inline constexpr std::size_t K_CAPSULE_KIND_COUNT = 3;

    /// @brief Holds a microphone in front of a computed cabinet or behind it. It has no color of
    /// its own.
    struct ComputedMicrophone
    {
            /// @brief Holds the nearest and the farthest microphone, in millimetres.
            static constexpr float K_NEAREST_MM = 10.0f, K_FARTHEST_MM = 1000.0f;

            /// @brief Holds how far from the cone's middle a microphone may stand, in millimetres.
            static constexpr float K_WIDEST_OFFSET_MM = 200.0f;

            /// @brief Holds how far a microphone turns, in degrees.
            static constexpr float K_WIDEST_ANGLE_DEG = 75.0f;

            std::uint32_t speaker = 0; ///< Names the speaker it points at.
            float offset_mm = 30.0f;   ///< Holds the way from the cone's middle to the box's side;
                                       ///< negative to the other side.
            float distance_mm = 50.0f; ///< Holds the way from the baffle, or from the back.
            float angle_deg = 0.0f;    ///< Holds the turn away from the box's side.
            bool behind = false;       ///< Puts it behind the cabinet.
            CapsuleKind capsule = CapsuleKind::Pressure; ///< Holds what it reacts to.
    };

    /// @brief Reports whether two microphones stand and hear alike.
    bool operator==(const ComputedMicrophone& left, const ComputedMicrophone& right) noexcept;

    /// @brief Returns a microphone with every setting inside its range.
    /// @param speakers How many speakers the cabinet has.
    ComputedMicrophone within_limits(ComputedMicrophone microphone, std::size_t speakers) noexcept;
} // namespace SushiDSP
