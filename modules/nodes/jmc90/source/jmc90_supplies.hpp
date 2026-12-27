/**************************************************************************/
/* jmc90_supplies.hpp                                                     */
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
 * @file jmc90_supplies.hpp
 * @brief Defines the JMC 90's tube supply and the rails its op-amps clip at.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <algorithm>

namespace SushiDSP::Jmc90Parts
{
    /// @brief The preamplifier tubes' supply, in volts.
    inline constexpr double K_SUPPLY_VOLTS = 350.0;

    /// @brief How far an op-amp on 15 V rails swings, in volts.
    inline constexpr float K_OP_AMP_SWING_VOLTS = 13.5f;

    /// @brief Holds an op-amp's output between its rails.
    inline float held_by_rails(float volts)
    {
        return std::clamp(volts, -K_OP_AMP_SWING_VOLTS, K_OP_AMP_SWING_VOLTS);
    }
} // namespace SushiDSP::Jmc90Parts
