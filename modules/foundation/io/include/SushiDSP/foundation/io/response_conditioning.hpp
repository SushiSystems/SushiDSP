/**************************************************************************/
/* response_conditioning.hpp                                              */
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
 * @file response_conditioning.hpp
 * @brief Declares the steps that condition an impulse response: its fade and its level.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <vector>

namespace SushiDSP
{
    /// @brief Fades the end of a response out along half a cosine.
    /// @param length How many samples the fade takes; the whole response at the most.
    void fade_out(std::vector<float>& samples, std::size_t length);

    /// @brief Computes the gain that brings a response's average level over a band to 0 dB.
    /// @return The gain; 1 for a response without samples or a band without a bin.
    double band_level_gain(const std::vector<float>& samples, double sample_rate, float low_hz,
                           float high_hz);
} // namespace SushiDSP
