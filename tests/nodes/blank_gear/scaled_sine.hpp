/**************************************************************************/
/* scaled_sine.hpp                                                        */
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
 * @file scaled_sine.hpp
 * @brief Plays the quiet sine the blank gear's tests listen to.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>

namespace TestSupport
{
    /// @brief The rate the sine is played at.
    inline constexpr double K_SINE_RATE = 48000.0;

    /// @brief The block the sine is played in.
    inline constexpr std::uint32_t K_SINE_BLOCK = 64;

    /// @brief Returns the sine, multiplied.
    inline std::vector<float> scaled_sine(float gain)
    {
        std::vector<float> sine = SushiDSP::measure::sine_stimulus(440.0, K_SINE_RATE, 1024, 0.25f);
        for (float& sample : sine)
        {
            sample *= gain;
        }
        return sine;
    }

    /// @brief Returns what a node makes of the sine.
    inline std::vector<float> played_sine(SushiDSP::AudioNode& node)
    {
        return SushiDSP::measure::render(node, scaled_sine(1.0f), K_SINE_RATE, K_SINE_BLOCK);
    }
} // namespace TestSupport
