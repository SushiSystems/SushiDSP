/**************************************************************************/
/* response_finish.hpp                                                    */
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
 * @file response_finish.hpp
 * @brief Declares the last steps that make measured responses into files' contents.
 * @author Mustafa Garip
 * @see docs/design/SUSHIDSP/DECONVOLVER.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/foundation/io/ir.hpp>

namespace SushiDSP
{
    /// @brief Names what is done to a response before it is handed out.
    enum class ResponseMode : std::uint8_t
    {
        Ready, /**< Trimmed, faded, levelled and at the rate asked for. */
        Raw    /**< As it was measured, at the recording's rate. */
    };

    /// @brief Holds what a response is made into. Raw reads only the mode.
    struct ResponseFormat
    {
            ResponseMode mode = ResponseMode::Ready; ///< Names what is done.
            double sample_rate = 48000.0;            ///< Holds the rate in Hz.
            double length_ms = 200.0;                ///< Holds the length.
    };

    /// @brief Holds a response as the division leaves it.
    struct MeasuredResponse
    {
            std::vector<float> samples; ///< Holds the response.
            std::size_t position = 0;   ///< Holds the recording's sample its first one stands for.
    };

    /// @brief Returns where the sound of a response arrives: the first sample within 20 ms of its
    /// peak that reaches a twentieth of it.
    std::size_t arrival_of(const std::vector<float>& response, double sample_rate);

    /// @brief Finishes the responses of one take together, so that their differences in arrival and
    /// in level stay.
    /// @param sample_rate The recordings' rate in Hz.
    /// @return One response for each, in the same order.
    std::vector<Ir> finish_responses(const std::vector<MeasuredResponse>& take, double sample_rate,
                                     const ResponseFormat& format);
} // namespace SushiDSP
