/**************************************************************************/
/* program_functions.hpp                                                  */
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
 * @file program_functions.hpp
 * @brief Declares the functions a module exports, as the module's README lists them.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <cstddef>

namespace SushiDSP
{
    /// @brief Names the functions a module exports, in the order of K_PROGRAM_FUNCTIONS.
    enum class ProgramFunction : std::size_t
    {
        Abi,          /**< Tells the version of the interface. */
        Oversampling, /**< Tells the rate it wants. */
        KnobCount,    /**< Counts the knobs. */
        KnobText,     /**< Tells one of a knob's texts. */
        KnobValue,    /**< Tells one of a knob's values. */
        Prepare,      /**< Starts anew at a rate. */
        SetKnob,      /**< Moves a knob. */
        Process,      /**< Renders samples. */
        Reset         /**< Forgets the sound. */
    };

    /// @brief Describes a function: a letter for each value, i for i32, f for f32, d for f64.
    struct ProgramSignature
    {
            const char* name;       ///< Holds the name it is exported by.
            const char* parameters; ///< Holds a letter for each argument.
            const char* results;    ///< Holds a letter for each result.
    };

    /// @brief Lists every function of the interface.
    inline constexpr std::array<ProgramSignature, 9> K_PROGRAM_FUNCTIONS{{
        {"sushidsp_abi", "", "i"},
        {"sushidsp_oversampling", "", "i"},
        {"sushidsp_knob_count", "", "i"},
        {"sushidsp_knob_text", "ii", "i"},
        {"sushidsp_knob_value", "ii", "f"},
        {"sushidsp_prepare", "d", "i"},
        {"sushidsp_set_knob", "if", ""},
        {"sushidsp_process", "i", ""},
        {"sushidsp_reset", "", ""},
    }};
} // namespace SushiDSP
