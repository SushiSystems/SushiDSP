/**************************************************************************/
/* hv4_parameters.hpp                                                     */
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
 * @file hv4_parameters.hpp
 * @brief Declares the HV-4's panel: each control's index and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

namespace SushiDSP::Hv4Parts
{
    /// @brief Numbers the panel in descriptor order; the first five rows are channel 3's.
    struct Control
    {
            static constexpr std::size_t K_CH3_GAIN = 0;    ///< Channel 3's gain.
            static constexpr std::size_t K_CH3_BASS = 1;    ///< Channel 3's bass.
            static constexpr std::size_t K_CH3_MIDDLE = 2;  ///< Channel 3's middle.
            static constexpr std::size_t K_CH3_TREBLE = 3;  ///< Channel 3's treble.
            static constexpr std::size_t K_CH3_VOLUME = 4;  ///< Channel 3's volume.
            static constexpr std::size_t K_DEEP = 5;        ///< The master section's Deep.
            static constexpr std::size_t K_PRESENCE = 6;    ///< The master section's Presence.
            static constexpr std::size_t K_MASTER = 7;      ///< The master volume.
            static constexpr std::size_t K_INPUT_TRIM = 8;  ///< The input trim.
            static constexpr std::size_t K_OUTPUT = 9;      ///< The output level.
            static constexpr std::size_t K_CHANNEL = 10;    ///< The channel selector.
            static constexpr std::size_t K_CH1_GAIN = 11;   ///< Channel 1's gain.
            static constexpr std::size_t K_CH1_BASS = 12;   ///< Channel 1's bass.
            static constexpr std::size_t K_CH1_MIDDLE = 13; ///< Channel 1's middle.
            static constexpr std::size_t K_CH1_TREBLE = 14; ///< Channel 1's treble.
            static constexpr std::size_t K_CH1_VOLUME = 15; ///< Channel 1's volume.
            static constexpr std::size_t K_CH1_BRIGHT = 16; ///< Channel 1's Bright switch.
            static constexpr std::size_t K_CH2_GAIN = 17;   ///< Channel 2's gain.
            static constexpr std::size_t K_CH2_BASS = 18;   ///< Channel 2's bass.
            static constexpr std::size_t K_CH2_MIDDLE = 19; ///< Channel 2's middle.
            static constexpr std::size_t K_CH2_TREBLE = 20; ///< Channel 2's treble.
            static constexpr std::size_t K_CH2_VOLUME = 21; ///< Channel 2's volume.
            static constexpr std::size_t K_CH2_BRIGHT = 22; ///< Channel 2's Bright switch.
            static constexpr std::size_t K_CH4_GAIN = 23;   ///< Channel 4's gain.
            static constexpr std::size_t K_CH4_BASS = 24;   ///< Channel 4's bass.
            static constexpr std::size_t K_CH4_MIDDLE = 25; ///< Channel 4's middle.
            static constexpr std::size_t K_CH4_TREBLE = 26; ///< Channel 4's treble.
            static constexpr std::size_t K_CH4_VOLUME = 27; ///< Channel 4's volume.
            static constexpr std::size_t K_COUNT = 28;      ///< The whole panel.
    };

    /// @brief Returns the panel's descriptors, in index order.
    const std::array<ParameterDescriptor, Control::K_COUNT>& descriptors();
} // namespace SushiDSP::Hv4Parts
