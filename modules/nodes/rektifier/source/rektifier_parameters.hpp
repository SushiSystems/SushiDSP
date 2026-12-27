/**************************************************************************/
/* rektifier_parameters.hpp                                               */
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
 * @file rektifier_parameters.hpp
 * @brief Declares the Rektifier's panel: each control's index and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

namespace SushiDSP::Rektifiers
{
    /// @brief Numbers one channel's controls from its first one.
    struct ChannelControl
    {
            static constexpr std::size_t K_GAIN = 0;      ///< The gain pot.
            static constexpr std::size_t K_TREBLE = 1;    ///< The treble pot.
            static constexpr std::size_t K_MIDDLE = 2;    ///< The middle pot.
            static constexpr std::size_t K_BASS = 3;      ///< The bass pot.
            static constexpr std::size_t K_PRESENCE = 4;  ///< The presence pot.
            static constexpr std::size_t K_MASTER = 5;    ///< The channel's master pot.
            static constexpr std::size_t K_MODE = 6;      ///< The voicing switch.
            static constexpr std::size_t K_RECTIFIER = 7; ///< The channel's rectifiers.
            static constexpr std::size_t K_WATTAGE = 8;   ///< Every pair of tubes or one.
            static constexpr std::size_t K_COUNT = 9;     ///< How many controls a channel has.
    };

    /// @brief Numbers the panel in descriptor order.
    struct Control
    {
            static constexpr std::size_t K_CHANNEL = 0;       ///< The channel selector.
            static constexpr std::size_t K_FIRST_CHANNEL = 1; ///< Channel 1's first control.
            static constexpr std::size_t K_POWER =
                K_FIRST_CHANNEL + 3 * ChannelControl::K_COUNT;        ///< Bold or spongy.
            static constexpr std::size_t K_INPUT_TRIM = K_POWER + 1;  ///< The input trim.
            static constexpr std::size_t K_OUTPUT = K_INPUT_TRIM + 1; ///< The output level.
            static constexpr std::size_t K_COUNT = K_OUTPUT + 1;      ///< The whole panel.

            /// @brief Returns the index of one channel's control.
            /// @param channel Zero-based.
            static constexpr std::size_t of_channel(std::size_t channel, std::size_t control)
            {
                return K_FIRST_CHANNEL + channel * ChannelControl::K_COUNT + control;
            }
    };

    /// @brief Returns the panel's descriptors, in index order.
    const std::array<ParameterDescriptor, Control::K_COUNT>& descriptors();
} // namespace SushiDSP::Rektifiers
