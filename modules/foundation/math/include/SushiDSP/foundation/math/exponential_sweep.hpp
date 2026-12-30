/**************************************************************************/
/* exponential_sweep.hpp                                                  */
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
 * @file exponential_sweep.hpp
 * @brief Declares the exponential sine sweep that measurements play.
 * @author Mustafa Garip
 */

#pragma once

#include <vector>

namespace SushiDSP
{
    /// @brief Returns a sine whose frequency rises by the same number of octaves every second.
    /// @param sample_rate Sample rate in Hz.
    /// @param start_hz Frequency of its first sample.
    /// @param end_hz Frequency it reaches after `seconds`.
    /// @param amplitude Its peak.
    /// @pre 0 < start_hz < end_hz; sample_rate and seconds are positive.
    std::vector<float> exponential_sweep(double sample_rate, double start_hz, double end_hz,
                                         double seconds, float amplitude);
} // namespace SushiDSP
