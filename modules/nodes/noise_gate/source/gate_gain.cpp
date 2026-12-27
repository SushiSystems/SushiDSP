/**************************************************************************/
/* gate_gain.cpp                                                          */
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
 * @file gate_gain.cpp
 * @brief Implements the gate's gain.
 * @author Mustafa Garip & Sushi Systems
 */

#include "gate_gain.hpp"

#include <algorithm>
#include <cmath>

namespace SushiDSP::NoiseGateParts
{
    namespace
    {
        /// @brief The nepers in a decibel of amplitude.
        constexpr float K_NEPERS_PER_DB = 0.1151293f;
    } // namespace

    float GateGain::process_sample(const GateState& state, const GateTravel& travel)
    {
        if (state.is_open)
        {
            gain_ = std::min(1.0f, gain_ + 1.0f / travel.attack_samples);
            return gain_;
        }
        const float floor = std::exp(K_NEPERS_PER_DB * travel.floor_db);
        const float nepers =
            K_NEPERS_PER_DB * travel.floor_db * state.fall_factor / travel.release_samples;
        gain_ = std::max(floor, gain_ * std::exp(nepers));
        return gain_;
    }

    void GateGain::reset()
    {
        gain_ = 0.0f;
    }
} // namespace SushiDSP::NoiseGateParts
