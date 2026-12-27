/**************************************************************************/
/* jmc90_parameters.hpp                                                   */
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
 * @file jmc90_parameters.hpp
 * @brief Declares the JMC 90's panel: each control's index and its descriptor.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>

#include <SushiDSP/foundation/core/node_descriptor.hpp>

namespace SushiDSP::Jmc90Parts
{
    /// @brief Numbers the panel in descriptor order.
    struct Control
    {
            static constexpr std::size_t K_CHANNEL = 0;       ///< The channel selector.
            static constexpr std::size_t K_PREAMP_VOLUME = 1; ///< Channel A's drive.
            static constexpr std::size_t K_GAIN = 2;          ///< Channel B's drive.
            static constexpr std::size_t K_TREBLE = 3;        ///< The treble pot.
            static constexpr std::size_t K_MIDDLE = 4;        ///< The middle pot.
            static constexpr std::size_t K_BASS = 5;          ///< The bass pot.
            static constexpr std::size_t K_PRESENCE = 6;      ///< The presence pot.
            static constexpr std::size_t K_MASTER_A = 7;      ///< Channel A's master.
            static constexpr std::size_t K_MASTER_B = 8;      ///< Channel B's master.
            static constexpr std::size_t K_POWER = 9;         ///< The output power select.
            static constexpr std::size_t K_INPUT_TRIM = 10;   ///< The input trim.
            static constexpr std::size_t K_OUTPUT = 11;       ///< The output level.
            static constexpr std::size_t K_COUNT = 12;        ///< The whole panel.
    };

    /// @brief Returns the panel's descriptors, in index order.
    const std::array<ParameterDescriptor, Control::K_COUNT>& descriptors();
} // namespace SushiDSP::Jmc90Parts
