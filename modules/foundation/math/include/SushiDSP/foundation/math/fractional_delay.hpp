/**************************************************************************/
/* fractional_delay.hpp                                                   */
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
 * @file fractional_delay.hpp
 * @brief Delays a finite signal by a fraction of a sample without changing its spectrum's
 * magnitude.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <vector>

namespace SushiDSP
{
    /// @brief Delays a signal by any number of samples. Whole samples shift it; the rest passes a
    /// Thiran all-pass of the third order at the most, so no frequency changes its level.
    /// @param delay_samples The delay, zero or more.
    /// @param length How many samples the result holds.
    std::vector<float> delayed(const std::vector<float>& signal, double delay_samples,
                               std::size_t length);
} // namespace SushiDSP
