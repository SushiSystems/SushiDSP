/**************************************************************************/
/* run_rate.hpp                                                           */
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
 * @file run_rate.hpp
 * @brief Declares how blank gear raises its signal to the rate its programs run at.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <memory>

namespace SushiDSP::BlankGearParts
{
    /// @brief Raises a block to the rate the programs run at and brings it back.
    class RunRate
    {
        public:
            virtual ~RunRate() = default;

            /// @brief Raises a block.
            /// @return factor() x @p frames samples, valid until the next call.
            virtual const float* raise(const float* input, std::uint32_t frames) = 0;

            /// @brief Brings a block back.
            /// @param raised factor() x @p frames samples.
            /// @param output Takes @p frames samples.
            virtual void lower(const float* raised, std::uint32_t frames, float* output) = 0;

            /// @brief Reads how many samples stand for one of the host's.
            [[nodiscard]] virtual std::uint32_t factor() const noexcept = 0;

            /// @brief Reads the delay the way there and back adds, in the host's samples.
            [[nodiscard]] virtual std::uint32_t latency_samples() const = 0;

            /// @brief Clears the filters.
            virtual void reset() = 0;
    };

    /// @brief Returns the slowest rate that is at least what is asked for: 1, 4 or 8 times.
    /// @param max_block The most frames one block holds.
    [[nodiscard]] std::unique_ptr<RunRate> make_run_rate(std::uint32_t wanted,
                                                         std::uint32_t max_block);
} // namespace SushiDSP::BlankGearParts
