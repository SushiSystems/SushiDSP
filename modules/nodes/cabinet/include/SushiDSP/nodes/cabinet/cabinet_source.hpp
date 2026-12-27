/**************************************************************************/
/* cabinet_source.hpp                                                     */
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
 * @file cabinet_source.hpp
 * @brief Holds the sound of a response's file, ready to be set.
 * @author Mustafa Garip
 */

#pragma once

#include <string>
#include <vector>

namespace SushiDSP
{
    /// @brief Holds what a response's file holds, at the rate it is played at.
    struct CabinetSource
    {
            std::vector<float> samples; ///< Holds the file's sound, as far as a response reaches.
            double sample_rate = 0.0;   ///< Holds the rate of those samples.
            double gain = 1.0;          ///< Brings every file to the same loudness.
            std::string hash;           ///< Holds the hash of the sound before it was resampled.
    };

    /// @brief Names a file's sound by what it holds, whatever the file is called.
    std::string response_hash(const std::vector<float>& samples);

    /// @brief Resamples a file's sound and measures its loudness as IrLoader does.
    /// @param samples The file's one channel.
    /// @param source_rate The rate the file was recorded at.
    /// @param sample_rate The rate it is played at.
    /// @throws std::invalid_argument when a rate is not positive.
    CabinetSource make_cabinet_source(std::vector<float> samples, double source_rate,
                                      double sample_rate);
} // namespace SushiDSP
