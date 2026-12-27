/**************************************************************************/
/* amp5051_parameters.hpp                                                 */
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
 * @file amp5051_parameters.hpp
 * @brief Declares the 5051's panel: each control's index and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

namespace SushiDSP::Amp5051Parts
{
    /// @brief Numbers the panel in descriptor order.
    struct Control
    {
            static constexpr std::size_t K_PRE_GAIN = 0;          ///< The lead channel's gain.
            static constexpr std::size_t K_LOW = 1;               ///< The bass pot.
            static constexpr std::size_t K_MID = 2;               ///< The middle pot.
            static constexpr std::size_t K_HIGH = 3;              ///< The treble pot.
            static constexpr std::size_t K_POST_GAIN = 4;         ///< The lead channel's level.
            static constexpr std::size_t K_RESONANCE = 5;         ///< The bass in the feedback.
            static constexpr std::size_t K_PRESENCE = 6;          ///< The treble in the feedback.
            static constexpr std::size_t K_INPUT_TRIM = 7;        ///< The input trim.
            static constexpr std::size_t K_OUTPUT = 8;            ///< The output level.
            static constexpr std::size_t K_CHANNEL = 9;           ///< The channel selector.
            static constexpr std::size_t K_RHYTHM_PRE_GAIN = 10;  ///< The rhythm channel's gain.
            static constexpr std::size_t K_RHYTHM_POST_GAIN = 11; ///< The rhythm channel's level.
            static constexpr std::size_t K_BRIGHT = 12;           ///< The rhythm's Bright switch.
            static constexpr std::size_t K_CRUNCH = 13;           ///< The rhythm's Crunch switch.
            static constexpr std::size_t K_COUNT = 14;            ///< The whole panel.
    };

    /// @brief Returns the panel's descriptors, in index order.
    const std::array<ParameterDescriptor, Control::K_COUNT>& descriptors();

    /// @brief Returns the electrical position of a post gain: 0 dB is an audio pot at noon.
    double post_gain_position(float decibels);
} // namespace SushiDSP::Amp5051Parts
