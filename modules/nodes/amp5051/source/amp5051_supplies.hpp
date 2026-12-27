/**************************************************************************/
/* amp5051_supplies.hpp                                                   */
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
 * @file amp5051_supplies.hpp
 * @brief Defines the 5051's supply and its first stage, which both channels share.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/circuits/stages/biased_triode_stage.hpp>

namespace SushiDSP::Amp5051Parts
{
    /// @brief The preamplifier's supply, in volts.
    inline constexpr double K_SUPPLY_VOLTS = 340.0;

    /// @brief The input's 22 kOhm and 68 kOhm in series with a guitar.
    inline constexpr double K_INPUT_SOURCE_OHMS = 100000.0;

    /// @brief V1A: 220 kOhm over 1.82 kOhm and 1 uF.
    inline constexpr BiasedTriodeComponents K_V1A{
        {K_SUPPLY_VOLTS, 220000.0, 1820.0, 0.0}, {1.0e-6, 0.0}, K_INPUT_SOURCE_OHMS, 135000.0};
} // namespace SushiDSP::Amp5051Parts
