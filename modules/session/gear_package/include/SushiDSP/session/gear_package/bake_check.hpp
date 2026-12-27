/**************************************************************************/
/* bake_check.hpp                                                         */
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
 * @file bake_check.hpp
 * @brief Declares the test a piece of gear passes before it is handed on.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <map>
#include <string>

#include <SushiDSP/foundation/core/gear_modification.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>

namespace SushiDSP
{
    /// @brief Names what the test found.
    enum class BakeVerdict : std::uint8_t
    {
        Passed,         /**< The gear plays at every rate and every end of its knobs. */
        NotPrepared,    /**< A circuit of the changed parts cannot be solved. */
        NotFinite,      /**< An output is not a number, or grows past every bound. */
        StoppedProgram, /**< A program broke off. */
        Silent,         /**< Nothing is heard where the knobs start. */
        TooSlow         /**< A block takes longer to compute than to play. */
    };

    /// @brief Holds what the test measured.
    struct BakeReport
    {
            BakeVerdict verdict = BakeVerdict::Passed; ///< Holds what was found first.
            double sample_rate = 0.0; ///< Holds the rate it was found at; 0 when the gear passed.
            float loudness_db = 0.0f; ///< Holds the level where the knobs start, RMS in dBFS.
            float load = 0.0f; ///< Holds the time a block takes over the time it lasts, at 48 kHz.
    };

    /// @brief Plays a plucked string through a product at 44.1, 48 and 96 kHz, with the knobs where
    /// they start, all at the bottom and all at the top. Control thread; about a second.
    /// @param knobs Where the knobs start; a knob it does not name starts at its default.
    [[nodiscard]] BakeReport check_gear(const NodeDescriptor& product,
                                        const GearModification& modification,
                                        const std::map<std::string, float>& knobs);

    /// @brief Returns what a person reads for a verdict.
    [[nodiscard]] const char* message_of(BakeVerdict verdict);
} // namespace SushiDSP
