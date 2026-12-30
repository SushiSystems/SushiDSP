/**************************************************************************/
/* marker.hpp                                                             */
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
 * @file marker.hpp
 * @brief Declares the marker of a test tone and the search for it.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <vector>

namespace SushiDSP
{
    /// @brief Returns the marker: a tenth of a second from 200 Hz to 8 kHz with a peak of 1.
    std::vector<float> make_marker(double sample_rate);

    /// @brief Returns how strongly a signal agrees with a pattern laid at each of a row of places.
    /// @param begin The first place tried.
    /// @param places How many places are tried.
    /// @return One magnitude for each place the pattern fits at, `places` at the most.
    std::vector<float> agreement(const std::vector<float>& signal,
                                 const std::vector<float>& pattern, std::size_t begin,
                                 std::size_t places);

    /// @brief Returns how alike a signal and a pattern are at one place, whatever their levels.
    /// @return 1 for the same shape, 0 for a silent signal.
    /// @pre The pattern fits into the signal at `place`.
    double likeness(const std::vector<float>& signal, const std::vector<float>& pattern,
                    std::size_t place);

    /// @brief Returns how many samples a stretch of a signal is behind an earlier one, to a
    /// fraction of a sample.
    /// @param length Length of both stretches.
    /// @param furthest The largest lag looked for, in samples, either way.
    /// @pre Both stretches lie inside the signal.
    double lag_between(const std::vector<float>& signal, std::size_t earlier, std::size_t later,
                       std::size_t length, std::size_t furthest);
} // namespace SushiDSP
