/**************************************************************************/
/* program_abi.hpp                                                        */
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
 * @file program_abi.hpp
 * @brief Declares what a compiled program and SushiDSP agree on. Includes nothing, so both sides
 * read it.
 * @author Mustafa Garip
 */

#pragma once

namespace SushiDSP::ProgramAbi
{
    /// @brief Holds the version sushidsp_abi() returns. A module of another version is refused.
    inline constexpr int K_VERSION = 1;

    /// @brief Holds the length of the block a program owns, in samples.
    inline constexpr int K_BLOCK_SAMPLES = 4096;

    /// @brief Holds how many knobs a program may have.
    inline constexpr int K_MOST_KNOBS = 64;

    /// @brief Holds the length of the longest id, label or unit, in bytes.
    inline constexpr int K_MOST_TEXT_BYTES = 32;

    /// @brief Holds the largest memory a program gets, in bytes.
    inline constexpr long long K_MOST_MEMORY_BYTES = 64ll * 1024 * 1024;

    /// @brief Names what sushidsp_knob_text() returns.
    enum class KnobText : int
    {
        Id,    /**< The name the panel's knob is found by. */
        Label, /**< What a person reads. */
        Unit   /**< The unit, or "". */
    };

    /// @brief Names what sushidsp_knob_value() returns.
    enum class KnobValue : int
    {
        Lowest,  /**< The left end. */
        Highest, /**< The right end. */
        Start    /**< Where it stands at first. */
    };
} // namespace SushiDSP::ProgramAbi
