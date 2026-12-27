/**************************************************************************/
/* mark2k_parameters.hpp                                                  */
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
 * @file mark2k_parameters.hpp
 * @brief Declares the Mark IIK's panel: each control's index and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

namespace SushiDSP::Mark2kParts
{
    /// @brief Numbers the panel in descriptor order.
    struct Control
    {
            static constexpr std::size_t K_VOLUME_1 = 0;      ///< The pot before V1B.
            static constexpr std::size_t K_TREBLE = 1;        ///< The treble pot.
            static constexpr std::size_t K_BASS = 2;          ///< The bass pot.
            static constexpr std::size_t K_MIDDLE = 3;        ///< The middle pot.
            static constexpr std::size_t K_LEAD_DRIVE = 4;    ///< The pot before V3B.
            static constexpr std::size_t K_LEAD_MASTER = 5;   ///< The lead channel's level.
            static constexpr std::size_t K_MASTER_1 = 6;      ///< The level of both channels.
            static constexpr std::size_t K_PRESENCE = 7;      ///< The rheostat in the feedback.
            static constexpr std::size_t K_FIRST_BAND = 8;    ///< The 80 Hz slider.
            static constexpr std::size_t K_BAND_COUNT = 5;    ///< How many sliders.
            static constexpr std::size_t K_INPUT_TRIM = 13;   ///< The input trim.
            static constexpr std::size_t K_OUTPUT = 14;       ///< The output level.
            static constexpr std::size_t K_BRIGHT = 15;       ///< The switch on Volume 1.
            static constexpr std::size_t K_DEEP = 16;         ///< The switch on Master 1.
            static constexpr std::size_t K_EQUALIZER = 17;    ///< The equalizer's switch.
            static constexpr std::size_t K_CHANNEL = 18;      ///< The channel selector.
            static constexpr std::size_t K_TREBLE_SHIFT = 19; ///< The switch on the treble pot.
            static constexpr std::size_t K_BASS_SHIFT = 20;   ///< The switch on the bass pot.
            static constexpr std::size_t K_LEAD_BRIGHT = 21;  ///< The switch on Lead Master.
            static constexpr std::size_t K_POWER = 22;        ///< The power switch.
            static constexpr std::size_t K_COUNT = 23;        ///< The whole panel.
    };

    /// @brief The positions of the channel selector.
    enum class Channel : std::uint8_t
    {
        Rhythm, /**< V1B into V2A through the 3.3 MOhm bridge. */
        Lead    /**< The two lead stages beside the bridge. */
    };

    /// @brief The positions of the equalizer's switch.
    enum class EqualizerSwitch : std::uint8_t
    {
        Out, /**< The traps are lifted off ground. */
        In,  /**< The traps are in. */
        Auto /**< The traps are in while the lead channel sounds. */
    };

    /// @brief Returns the panel's descriptors, in index order.
    const std::array<ParameterDescriptor, Control::K_COUNT>& descriptors();
} // namespace SushiDSP::Mark2kParts
